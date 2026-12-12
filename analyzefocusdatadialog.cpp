#include "analyzefocusdatadialog.h"
#include "ui_analyzefocusdatadialog.h"
#include <QFileDialog>
#include "defines.h"
#include "mainwindow.h"
#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

AnalyzeFocusDataDialog::AnalyzeFocusDataDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AnalyzeFocusDataDialog)
{
    ui->setupUi(this);
}


AnalyzeFocusDataDialog::~AnalyzeFocusDataDialog()
{
    delete ui;
}


void AnalyzeFocusDataDialog::ShowTheDialog() {

    show();
}


void AnalyzeFocusDataDialog::on_CloseButton_clicked() {

    hide();
}


void AnalyzeFocusDataDialog::on_StartButton_clicked() {

    if (ui->ScanExistingImagesRadioButton) {
        ProcessExistingImages();
    } else {
        ProcessNewImages();
    }
}


void AnalyzeFocusDataDialog::ProcessNewImages() {

}


void AnalyzeFocusDataDialog::ProcessExistingImages() {

    bool doPhotCals;
    int numPts;
    char dirName[200], Message[500], fileName[300];
    QString dir;
    double focusPos[100], airTemp[100];

    // Turn off Main Status updating

    DontUpdate = true;
    AbortButtonClicked = false;

    // Get desired data collection method

    doPhotCals = ui->DoPhotCalsCheckBox->isChecked();

    // Get list of image files to process

    strncpy(dirName, qPrintable(ui->DirLineEdit->text()), sizeof(dirName)-1);
    sprintf(Message, "*** INFO - Starting batch image processing in dir: %s\n", dirName);
    mainWindow->StatusPrint(Message);
    usleep(500000);

        /* Get a list of fits files in directory */

    dir = QString(dirName);
    QDir directory(dir);
    QStringList files = directory.entryList(QStringList() << "*.fits", QDir::Files);

    // Main loop to process each image

    numPts = 0;
    for (int iFile=0; iFile<files.length(); iFile++) {
        strncpy(fileName, directory.absoluteFilePath(files.at(iFile)).toLocal8Bit().constData(), sizeof(fileName)-1);
        sprintf(Message, "*** INFO - Processing fits file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        readLight(fileName, &ccd->Image);
//        loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        usleep(10000);

        // Do photometry cals

        if (doPhotCals) {
            DoCalibrations(singleSettings.BiasDir, singleSettings.biasOption,
                           singleSettings.DarkDir, singleSettings.darkOption,
                           singleSettings.FlatDir, singleSettings.flatOption, ccd);
        }

        // Get data from this image

        if (numPts == 0) {
            focusPos[numPts] = ccd->Image.light_frame.focusPosition;
            airTemp[numPts++] = ccd->Image.light_frame.AirTemp;
        } else if (ccd->Image.light_frame.focusPosition != focusPos[numPts-1]) {
            focusPos[numPts] = ccd->Image.light_frame.focusPosition;
            airTemp[numPts++] = ccd->Image.light_frame.AirTemp;
        }

        DoMainEvents();
        usleep(10000);
        if (AbortButtonClicked) return;
    }

    // Analyze the collected data  (currently, just write to a csv file)

    FILE *fptr = fopen("/home/Observatory/ImageData/focus.csv", "w");

    for (int i=0; i<numPts; i++) {
        fprintf(fptr, "%lf, %lf\n", airTemp[i], focusPos[i]);
        sprintf(Message, "*** Info - Air Temp, Focus Pos.: %lf, %lf", airTemp[i], focusPos[i]);
        mainWindow->StatusPrint(Message);
    }
    fclose(fptr);

    sprintf(Message, "*** Info - Wrote out %i different focus-air pairs", numPts);
}


void AnalyzeFocusDataDialog::on_AbortButton_clicked() {

    AbortButtonClicked = true;
}


void AnalyzeFocusDataDialog::on_SelectDirButton_clicked() {


    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DirLineEdit->setText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

