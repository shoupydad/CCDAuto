#include "calibrateimagesdialog.h"
#include "ui_calibrateimagesdialog.h"
#include <QFileDialog>
#include "defines.h"
#include "externs.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "defines.h"

extern MainWindow *mainWindow;

CalibrateImagesDialog::CalibrateImagesDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CalibrateImagesDialog)
{
    ui->setupUi(this);
}

CalibrateImagesDialog::~CalibrateImagesDialog()
{
    delete ui;
}


void CalibrateImagesDialog::ShowTheDialog() {

    show();
}


void CalibrateImagesDialog::on_SetCalsButton_clicked() {

    // Ask user to update calibration settings, biases, darks, flats, etc.

    if (openCalibrateDialog == nullptr)
        openCalibrateDialog = new OpenCalibrateDialog;

    if (! openCalibrateDialog->ShowTheDialog(&singleSettings))
        return;
}


void CalibrateImagesDialog::on_StartButton_clicked() {

    bool doPhotCals, doAstroCals;
    int answer;
    char rawDirName[200], calDirName[200], Message[500], rawFileName[300], calFileName[400];
    QString dir;
    bool reTry;
    double meanPosErr;

    // Turn off Main Status updating

    DontUpdate = true;
    AbortButtonClicked = false;

    // Get cals to do...

    doPhotCals = ui->DoPhotoCalsCheckBox->isChecked();
    doAstroCals = ui->DoAstrometryCalsCheckBox->isChecked();

    // Check if any calibrations are requested...

    if ((! doPhotCals) && (! doAstroCals)) {
        mainWindow->StatusPrint("*** Info - Not doing photometry or astrometry cals, nothing to do...");
        DontUpdate = false;
        return;
    }

    // If photometry cals are required, make sure settings have be set

    if (doPhotCals) {
        answer = yesNoDialog->ShowTheDialog("Have you setup the photometry calibrations (bias, darks, flats)?");
        if (answer != YES) {
            DontUpdate = false;
            return;
        }
    }

    // ALS - 2025-09-11 Taken out because now do auto astrometry using astromentry.net command-line commands
    // If astrometry cals are required, make sure the current image as a valid solution

    // if (doAstroCals) {
    //     answer = yesNoDialog->ShowTheDialog("Have you done an astrometry calibration on current image?");
    //     if (answer != YES) {
    //         DontUpdate = false;
    //         return;
    //     }

    //     if (ccd->Image.plateSolution.status != 0) {
    //         mainWindow->StatusPrint("*** Warning - Current image doesn't seem to have a valid plate solution");
    //         DontUpdate = false;
    //         return;
    //     }
    // }

    // Get Raw & Cal directories of images

    strncpy(rawDirName, qPrintable(ui->RawDirLineEdit->text()), sizeof(rawDirName)-1);
    sprintf(Message, "*** INFO - Starting batch image processing in raw dir: %s\n", rawDirName);
    mainWindow->StatusPrint(Message);
    usleep(500000);

    strncpy(calDirName, qPrintable(ui->CalDirLineEdit->text()), sizeof(calDirName)-1);
    sprintf(Message, "*** INFO - Writing calibrated images to cal dir: %s\n", calDirName);
    mainWindow->StatusPrint(Message);
    usleep(500000);

        /* Get a list of fits files in raw directory */

    dir = QString(rawDirName);
    QDir directory(dir);
    QStringList files = directory.entryList(QStringList() << "*.fits", QDir::Files);

    // Main loop to process each image

    for (int iFile=0; iFile<files.length(); iFile++) {
        strncpy(rawFileName, directory.absoluteFilePath(files.at(iFile)).toLocal8Bit().constData(), sizeof(rawFileName)-1);
        sprintf(Message, "*** INFO - Processing raw fits file: %s\n", rawFileName);
        mainWindow->StatusPrint(Message);
        readLight(rawFileName, &ccd->Image);
        loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        usleep(10000);

        // Do photometry cals

        if (doPhotCals) {
            DoCalibrations(singleSettings.BiasDir, singleSettings.biasOption,
                           singleSettings.DarkDir, singleSettings.darkOption,
                           singleSettings.FlatDir, singleSettings.flatOption, ccd);
        }

        // Do astrometry cals

        if (doAstroCals) {
            if (! doPlateSolutionAstrometryNet()) {
                if (ccd->Image.plateSolution.status != 0) {
                    if (plateSolution.status != 0) {
                        mainWindow->StatusPrint("*** FATAL - Don't have valid plate solution, aborting...\n");
                        DontUpdate = false;
                        return;
                    }
                    memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(plateSolution));
                }
                if (! updateListStars(&ccd->Image, CurrentStarList)) {

                    // Stars shifted?  Ask user what to do...

                        sprintf(Message, "*** Warning - failed to update list star positions for image: %s", rawFileName);
                        mainWindow->StatusPrint(Message);
                        if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTIMAGEWINDOW)) {
                            DontUpdate = false;
                            return;
                        }
                    if (! reTry) {
                        continue;
                    }
                }
                if (! UpdatePlateSolution(ccd, &meanPosErr)) {
                    mainWindow->StatusPrint("*** Warning - can't update this image's plate solution");
                    usleep(10000);
                } else {
                    memcpy(&plateSolution, &ccd->Image.plateSolution, sizeof(plateSolution));
                }
                if (meanPosErr > 5.0) { // Stars shifted?  Ask user what to do...
                    sprintf(Message, "*** Warning - Large mean position error: %lf", meanPosErr);
                    mainWindow->StatusPrint(Message);
                    if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTIMAGEWINDOW)) {
                        DontUpdate = false;
                        return;
                    }
                    if (! reTry) {
                        continue;
                    }
                }
            } else {
                int numStars = StandardStarsToStarList(mainWindow->standardStarHead, &CurrentStarList);
                sprintf(Message, "*** INFO - Star list define with %d stars...\n", numStars);
                mainWindow->StatusPrint(Message);
            }
        }

        char *cPtr1 = strrchr(rawFileName, '/');
        if (cPtr1 == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't find end of path in image file name.");
            DontUpdate = false;
            return;
        }
        cPtr1++;
        char *cPtr2 = strrchr(rawFileName, '.');
        if (cPtr1 == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't find start of file extension in image file name.");
            DontUpdate = false;
            return;
        }
        cPtr2 -= 3;
        char baseName[100];
        memset(baseName, 0, sizeof(baseName));
        strncpy(baseName, cPtr1, (cPtr2-cPtr1));

        if (doPhotCals) {
            sprintf(calFileName, "%s/%s.fits", calDirName, baseName);
        } else {
            sprintf(calFileName, "%s/Working/%sraw.fits", calDirName, baseName);
        }
        writeFITS(&ccd->Image, LIGHT_INDEX, calFileName, ccd->Image.ObjectName);
        sprintf(Message, "*** Info - Calibrated and wrote image file: %s", calFileName);
        mainWindow->StatusPrint(Message);
        DoMainEvents();
        usleep(10000);
        if (AbortButtonClicked) return;
    }
}


void CalibrateImagesDialog::on_SelectDirButton_clicked() {

}


void CalibrateImagesDialog::on_CloseButton_clicked() {

    hide();
}

void CalibrateImagesDialog::on_AbortButton_clicked() {

    AbortButtonClicked = true;
}


void CalibrateImagesDialog::on_SelectRawDirButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->RawDirLineEdit->setText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void CalibrateImagesDialog::on_SelectCalDirButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->CalDirLineEdit->setText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

