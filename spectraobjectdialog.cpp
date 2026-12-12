#include "spectraobjectdialog.h"
#include "ui_spectraobjectdialog.h"

#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

SpectraObjectDialog::SpectraObjectDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SpectraObjectDialog)
{
    ui->setupUi(this);
}


SpectraObjectDialog::~SpectraObjectDialog() {
    delete ui;
}


void SpectraObjectDialog::ShowTheDialog(SPECTRASERIESSETTINGS *settings) {

    settingsPtr = settings;
    ccdPtr = ccd;
    SetSettings(settings);
    show();
}


void SpectraObjectDialog::HideTheDialog() {

    hide();
}


void SpectraObjectDialog::SetSettings(SPECTRASERIESSETTINGS *settings) {

    char buffer[80];

    // Set exposure time

    ui->ExposureDoubleSpinBox->setValue(settings->exposureTime);

<<<<<<< HEAD
    // Set number of frames to acquire

    ui->NumFramesSpinBox->setValue(settings->numFrames);

=======
>>>>>>> 76b5ed7e130f4a6dd3d4020b58dd31b235e7dd39
    // Set frame size

    sprintf(buffer, "%i, %i, %i, %i", settings->x, settings->y, settings->w, settings->h);
    ui->FrameSizeTextEdit->clear();
    ui->FrameSizeTextEdit->appendPlainText(buffer);

    // Set binning mode

    if (settings->binning == 0)
        ui->Binning1x1RadioButton->setChecked(true);
    else if (settings->binning == 1)
        ui->Binning2x2RadioButton->setChecked(true);
    else
        ui->Binning3x3RadioButton->setChecked(true);

    // Set Bias directory

    ui->BiasDirTextEdit->setPlainText(settings->BiasDir);

    // Set Bias option

    ui->BiasOptionsComboBox->setCurrentIndex(settings->biasOption);

    // Set Dark directory

    ui->DarkDirTextEdit->setPlainText(settings->DarkDir);

    // Set Dark option

    ui->DarkOptionsComboBox->setCurrentIndex(settings->darkOption);
    if (settings->darkMethod == DARK_FRAME_METHODS::STANDARD) {
        ui->StandardDarkMethodRadioButton->setChecked(true);
    } else {
        ui->RateDarkMethodRadioButton->setChecked(true);
    }

    // Set Flat directory

    ui->FlatDirTextEdit->setPlainText(settings->FlatDir);

    // Set Flat option

    ui->FlatOptionsComboBox->setCurrentIndex(settings->flatOption);

    // Set spectra directory

    ui->SpectraDirTextEdit->setPlainText(settings->imageDir);

    // Set Misc. settings

    ui->SaveEachFrameCheckBox->setChecked(settings->SaveRawImages);
    ui->ObjectNameTextEdit->setPlainText(settings->objectName);
}


void SpectraObjectDialog::GetSettings(SPECTRASERIESSETTINGS *settings) {

    const char *buffer;

    // Get starting sequence #

    settings->startSeqNum = ui->StartSeqNumSpinBox->value();

<<<<<<< HEAD
    // Get number of frames to acquire

    settings->numFrames = ui->NumFramesSpinBox->value();

=======
>>>>>>> 76b5ed7e130f4a6dd3d4020b58dd31b235e7dd39
    // Get exposure time

    settings->exposureTime = ui->ExposureDoubleSpinBox->value();

    // Get binning

    if (ui->Binning1x1RadioButton->isChecked()) {
        settings->binning = 0;
    } else if(ui->Binning2x2RadioButton->isChecked()) {
        settings->binning = 1;
    } else {
        settings->binning = 2;
    }

    // Get ccd frame size

    buffer = qPrintable(ui->FrameSizeTextEdit->toPlainText());

    sscanf(buffer, "%d, %d, %d, %d", &settings->x,
           &settings->y, &settings->w, &settings->h);

    /* Check Validity of frame settings */

    int b = settings->binning;
    if ((settings->x < 0) || (settings->x >= ccdPtr->info.readoutInfo[b].width) ||
        (settings->y < 0) || (settings->y >= ccdPtr->info.readoutInfo[b].height) ||
        (settings->h < 1) || (settings->h> ccdPtr->info.readoutInfo[b].height) ||
        (settings->w < 1) || (settings->w > ccdPtr->info.readoutInfo[b].width)) {
        char buffer[160];
        sprintf(buffer, "*** Warning - Invalid frame settings(x,y,w,h): %d, %d, %d, %d\n",
                settings->x, settings->y, settings->w, settings->h);
        mainWindow->StatusPrint(buffer);
    }

    /* Get bias, dark and flat frame options */

    settings->biasOption = ui->BiasOptionsComboBox->currentIndex();
    settings->darkOption = ui->DarkOptionsComboBox->currentIndex();
    if (ui->StandardDarkMethodRadioButton->isChecked()) {
        settings->darkMethod = DARK_FRAME_METHODS::STANDARD;
    } else {
        settings->darkMethod = DARK_FRAME_METHODS::RATE;
    }
    settings->flatOption = ui->FlatOptionsComboBox->currentIndex();

    // Get bias, dark and flat frame directories

    strncpy(settings->BiasDir, qPrintable(ui->BiasDirTextEdit->toPlainText()), sizeof(settings->BiasDir));
    strncpy(settings->DarkDir, qPrintable(ui->DarkDirTextEdit->toPlainText()), sizeof(settings->DarkDir));
    strncpy(settings->FlatDir, qPrintable(ui->FlatDirTextEdit->toPlainText()), sizeof(settings->FlatDir));
    strncpy(settings->imageDir, qPrintable(ui->SpectraDirTextEdit->toPlainText()), sizeof(settings->imageDir));

    // Get Misc. stuff

    settings->SaveRawImages = ui->SaveEachFrameCheckBox->isChecked();
    strncpy(settings->objectName, qPrintable(ui->ObjectNameTextEdit->toPlainText()), sizeof(settings->objectName));
}


void SpectraObjectDialog::on_SelectSpectraFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Spectra Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->SpectraDirTextEdit->clear();
    ui->SpectraDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraObjectDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraObjectDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraObjectDialog::on_SelectFlatFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Flat Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraObjectDialog::on_Binning1x1RadioButton_clicked(bool checked) {

    char buffer[80];

    if (checked) {
        settingsPtr->binning = 0;
        GetCCDFrameSettings(ccdPtr, &settingsPtr->x, &settingsPtr->y,
                            &settingsPtr->w, &settingsPtr->h, settingsPtr->binning);
        sprintf(buffer, "%d, %d, %d, %d", settingsPtr->x, settingsPtr->y, settingsPtr->w,
                settingsPtr->h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}


void SpectraObjectDialog::on_Binning2x2RadioButton_clicked(bool checked) {

    char buffer[80];
    if (checked) {
        settingsPtr->binning = 1;
        GetCCDFrameSettings(ccdPtr, &settingsPtr->x, &settingsPtr->y,
                            &settingsPtr->w, &settingsPtr->h, settingsPtr->binning);
        sprintf(buffer, "%d, %d, %d, %d", settingsPtr->x, settingsPtr->y, settingsPtr->w,
                settingsPtr->h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}


void SpectraObjectDialog::on_Binning3x3RadioButton_clicked(bool checked) {

    char buffer[80];
    if (checked) {
        settingsPtr->binning = 2;
        GetCCDFrameSettings(ccdPtr, &settingsPtr->x, &settingsPtr->y,
                            &settingsPtr->w, &settingsPtr->h, settingsPtr->binning);
        sprintf(buffer, "%d, %d, %d, %d", settingsPtr->x, settingsPtr->y, settingsPtr->w,
                settingsPtr->h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}


void SpectraObjectDialog::on_OkayButton_clicked() {

    GetSettings(settingsPtr);
    HideTheDialog();
}


void SpectraObjectDialog::on_ExecuteButton_clicked() {

    GetSettings(settingsPtr);
    HideTheDialog();
    ExposeSpectraSeriesFrames();
}


void SpectraObjectDialog::on_CancelButton_clicked() {

    HideTheDialog();
}
