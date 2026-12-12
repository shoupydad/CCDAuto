#include "sortimagesdialog.h"
#include "ui_sortimagesdialog.h"
#include <QFileDialog>
#include <QFile>
#include "defines.h"
#include "doroutines.h"
#include "mainwindow.h"
#include "externs.h"

extern MainWindow *mainWindow;


SortImagesDialog::SortImagesDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SortImagesDialog)
{
    ui->setupUi(this);
}

SortImagesDialog::~SortImagesDialog()
{
    delete ui;
}

void SortImagesDialog::ShowTheDialog() {

    AbortButtonClicked = false;

    show();
}

void SortImagesDialog::on_CloseButton_clicked() {

    hide();
    return;
}


void SortImagesDialog::on_StartButton_clicked() {

    bool sortOnHFD, sortOnPixVal, sortManually, doPhotCals;
    int answer, numGood, numBad;
    char dirName[200], Message[1000], fileName[300], newFileName[400];
    QString dir;
    bool okay, reTry, imageGood;
    double minHFD, maxHFD;

    // Turn off Main Status updating

    DontUpdate = true;
    AbortButtonClicked = false;

    // Get parms to sort on

    sortOnHFD = ui->HFDCheckBox->isChecked();
    sortOnPixVal = ui->PixValCheckBox->isChecked();
    sortManually = ui->ManuallyCheckBox->isChecked();

    // Check if any sorting method is requested...

    if ((! sortOnHFD) && (! sortOnPixVal) && (! sortManually)) {
        mainWindow->StatusPrint("*** Info - No sorting method selected, nothing to do...");
        DontUpdate = false;
        return;
    }

    // If sorting on HFD, ask if user has defined a star list & get min, max

    minHFD = maxHFD = 0.0;
    if (sortOnHFD) {
        answer = yesNoDialog->ShowTheDialog("Have you defined a star list for these images?");
        if (answer != YES) {
            DontUpdate = false;
            return;
        }
        minHFD = ui->HFDMinLineEdit->text().toDouble(&okay);
        if (! okay) {
            mainWindow->StatusPrint("*** Fatal - bad min HFD value, abort.");
            DontUpdate = false;
            return;
        }
        maxHFD = ui->HFDMaxLineEdit->text().toDouble(&okay);
        if (! okay) {
            mainWindow->StatusPrint("*** Fatal - bad max HFD value, abort.");
            DontUpdate = false;
            return;
        }
    }

    // If sorting on PixVal, get min, max

    if (sortOnPixVal) {
//        minPixVal = ui->PixValMinLineEdit->text().toDouble(&okay);
//        if (! okay) {
//            mainWindow->StatusPrint("*** Fatal - bad min pixel value, abort.");
//            DontUpdate = false;
//            return;
//        }
//        maxPixVal = ui->PixValMaxLineEdit->text().toDouble(&okay);
//        if (! okay) {
//            mainWindow->StatusPrint("*** Fatal - bad max pixel value, abort.");
//            DontUpdate = false;
//            return;
//        }
    }

    // Check if need to do photometry calibrations

    doPhotCals = ui->DoPhotCalsCheckBox->isChecked();

    // Get list of image files to process

    strncpy(dirName, qPrintable(ui->DirLineEdit->text()), sizeof(dirName));
    sprintf(Message, "*** INFO - Starting batch image processing in dir: %s\n", dirName);
    mainWindow->StatusPrint(Message);
    usleep(500000);

        /* Get a list of fits files in directory */

    dir = QString(dirName);
    QDir directory(dir);
    if (! directory.mkdir("Good")) {
        sprintf(Message, "*** Warning - Can't make 'Working' directory in %s (on_StartButton_clicked).", dirName);
        mainWindow->StatusPrint(Message);
        DontUpdate = false;
        return;
    }
    if (! directory.mkdir("Bad")) {
        sprintf(Message, "*** Warning - Can't make 'Working' directory in %s (on_StartButton_clicked).", dirName);
        mainWindow->StatusPrint(Message);
        DontUpdate = false;
        return;
    }
    QStringList files = directory.entryList(QStringList() << "*.fits", QDir::Files);

    // Main loop to process each image

    numGood = numBad = 0;
    for (int iFile=0; iFile<files.length(); iFile++) {
        imageGood = true;
        strncpy(fileName, directory.absoluteFilePath(files.at(iFile)).toLocal8Bit().constData(), sizeof(fileName));
        sprintf(Message, "*** INFO - Processing fits file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        readLight(fileName, &ccd->Image);
        loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        usleep(10000);

        // Do photometry calibrations if needed

        if (doPhotCals) {
            DoCalibrations(singleSettings.BiasDir, singleSettings.biasOption,
                           singleSettings.DarkDir, singleSettings.darkOption,
                           singleSettings.FlatDir, singleSettings.flatOption, ccd);
        }

        // Sort (good or bad) on star Half Flux Diameter

        if (sortOnHFD) {

            if (! updateListStars(&ccd->Image, CurrentStarList)) {

                // Stars shifted?  Ask user what to do...

                sprintf(Message, "*** Warning - failed to update list star positions for image: %s", fileName);
                mainWindow->StatusPrint(Message);
                if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTIMAGEWINDOW)) {
                    DontUpdate = false;
                    return;
                }
                if (! reTry) {
                    continue;
                }
            }

            STAR *sptr;
            sptr = CurrentStarList;
            double aveHFD, sumHFD = 0.0;
            int numStars = 0;
            while (sptr != nullptr) {
                doHalfFluxDiameter(&ccd->Image, sptr);
                sumHFD += sptr->hfd;
                numStars++;
                sptr = sptr->next;
            }
            if (numStars > 0) {
                aveHFD = sumHFD/numStars;
                sprintf(Message, "*** Info - Average HFD is %7.3f pixels\n", aveHFD);
                mainWindow->StatusPrint(Message);
                imageGood = ((aveHFD >= minHFD) && (aveHFD <= maxHFD));
            } else {
                mainWindow->StatusPrint("*** Warning - No stars found in this image.");
                answer = yesNoDialog->ShowTheDialog("Is this image good or bad (Yes=Good, No=Bad, Cancel=abort");
                if (answer == CANCEL) {
                    DontUpdate = false;
                    return;
                }
                imageGood = (answer == YES);
            }
        }

        if (sortOnPixVal) {

        }

        // If sort manually (visually), just display image and ask if good/bad

        if (sortManually) {
            answer = yesNoDialog->ShowTheDialog("Is this image good or bad (Yes=Good, No=Bad, Cancel=abort");
            if (answer == CANCEL) {
                DontUpdate = false;
                return;
            }
            imageGood = (answer == YES);
        }

        char *cPtr1 = strrchr(fileName, '/');
        if (cPtr1 == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't find end of path in image file name.");
            return;
        }
        cPtr1++;
        char *cPtr2 = strrchr(fileName, '.');
        if (cPtr1 == nullptr) {
            mainWindow->StatusPrint("*** Fatal - Can't find start of file extension in image file name.");
            return;
        }
        cPtr2 -= 3;
        char baseName[100];
        memset(baseName, 0, sizeof(baseName));
        strncpy(baseName, cPtr1, (cPtr2-cPtr1));

        if (imageGood) {
            sprintf(newFileName, "%s/Good/%s.fits", dirName, baseName);
            numGood++;
        } else {
            sprintf(newFileName, "%s/Bad/%sraw.fits", dirName, baseName);
            numBad++;
        }

//        writeFITS(&ccd->Image, LIGHT_INDEX, newFileName, ccd->Image.ObjectName);

        if (! QFile::copy(fileName, newFileName)) {
            sprintf(Message, "*** Fatal - Couldn't copy file %s to %s (abort.)", fileName, newFileName);
            mainWindow->StatusPrint(Message);
        }
        sprintf(Message, "*** Info - Wrote image file: %s", newFileName);
        mainWindow->StatusPrint(Message);
        DoMainEvents();
        usleep(10000);
        if (AbortButtonClicked) return;
    }

    sprintf(Message, "*** Info - Copied %i Good images and %i bad images out of %i total images", numGood, numBad, int(files.length()));
    mainWindow->StatusPrint(Message);
}


void SortImagesDialog::on_AbortButton_clicked() {

    AbortButtonClicked = true;
}


void SortImagesDialog::on_SelectDirButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DirLineEdit->setText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

