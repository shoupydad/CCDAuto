#include "darkframesettingsdialog.h"
#include "ui_darkframesettingsdialog.h"
#include <QFileDialog>
#include "externs.h"
#include "doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

DarkFrameSettingsDialog::DarkFrameSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DarkFrameSettingsDialog)
{
    ui->setupUi(this);
}


DarkFrameSettingsDialog::~DarkFrameSettingsDialog()
{
    delete ui;
}


void DarkFrameSettingsDialog::on_DarkFrameSelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkFrameBiasDirTextEdit->clear();
    ui->DarkFrameBiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void DarkFrameSettingsDialog::on_DarkFrameSelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkFrameDarkDirTextEdit->clear();
    ui->DarkFrameDarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void DarkFrameSettingsDialog::on_OkayButton_clicked() {

    hide();
    GetDarkFrameSettings(settingsPtr);
}


void DarkFrameSettingsDialog::on_ExecuteButton_clicked() {

    hide();
    GetDarkFrameSettings(settingsPtr);
    mainWindow->SetCurrentSeriesStatusLabel("Doing dark frames");
    DoDarkFrameSeries();
    mainWindow->SetCurrentSeriesStatusLabel("Finished dark frames");
}


void DarkFrameSettingsDialog::on_CancelButton_clicked() {

    hide();
}


void DarkFrameSettingsDialog::GetDarkFrameSettings(DARKFRAMESETTINGS *settings) {

    const char *buffer;

    /* exposure time */

    settings->exposureTime = ui->DarkFrameExposureDoubleSpinBox->value();

    /* # frames */

    settings->numFrames = ui->DarkFrameNumFramesspinBox->value();

    /* Which ccd */

    if (ui->DarkFrameImagingCCDRadioButton->isChecked()) {
        settings->whichCCD = 0;
    } else {
        settings->whichCCD = 1;
    }

    /* Binning */

    if (ui->DarkFrame1x1RadioButton->isChecked()) {
        settings->binning = 0;
    } else if(ui->DarkFrame2x2RadioButton->isChecked()) {
        settings->binning = 1;
    } else {
        settings->binning = 2;
    }

    /* ccd Frame size */

    buffer = qPrintable(ui->DarkFrameFrameSizeTextEdit->toPlainText());

    sscanf(buffer, "%d, %d, %d, %d", &settings->x,
        &settings->y, &settings->w, &settings->h);

    /* Save each frame? */

    settings->saveEachFrame = ui->DarkFrameSaveEachDarkCheckBox->isChecked();

    /* combine method */

    if (ui->DarkFrameMedianRadioButton->isChecked())
        settings->combineMethod = 1;
    else
        settings->combineMethod = 2;

    /* Get bias frame option */

    settings->biasOption = ui->DarkFrameBiasOptionsComboBox->currentIndex();

    // Get bias & dark frame directories

    strncpy(settings->BiasDir, qPrintable(ui->DarkFrameBiasDirTextEdit->toPlainText()), sizeof(settings->BiasDir)-1);
    strncpy(settings->imageDir, qPrintable(ui->DarkFrameDarkDirTextEdit->toPlainText()), sizeof(settings->imageDir)-1);

    if (ui->StandardTypeRadioButton->isChecked()) {
        settings->darkMethod = DARK_FRAME_METHODS::STANDARD;
    } else {
        settings->darkMethod = DARK_FRAME_METHODS::RATE;
    }

    return;
}


void DarkFrameSettingsDialog::SetDarkFrameSettings(DARKFRAMESETTINGS *settings) {

    char buffer[80];

    // Set exposure time for each dark

    ui->DarkFrameExposureDoubleSpinBox->setValue(settings->exposureTime);

    // Set # of dark frames

    ui->DarkFrameNumFramesspinBox->setValue(settings->numFrames);

    // Set frame size

    sprintf(buffer, "%i, %i, %i, %i", settings->x, settings->y, settings->w, settings->h);
    ui->DarkFrameFrameSizeTextEdit->clear();
    ui->DarkFrameFrameSizeTextEdit->appendPlainText(buffer);

    // Set which ccd

    if (settings->whichCCD == 0)
        ui->DarkFrameImagingCCDRadioButton->setChecked(true);
    else
        ui->DarkFrameTrackingCCDRadioButton->setChecked(true);

    // Set binning mode

    if (settings->binning == 0)
        ui->DarkFrame1x1RadioButton->setChecked(true);
    else if (settings->binning == 1)
        ui->DarkFrame2x2RadioButton->setChecked(true);
    else
        ui->DarkFrame3x3RadioButton->setChecked(true);

    // Set if saving each dark frame

    ui->DarkFrameSaveEachDarkCheckBox->setChecked(settings->saveEachFrame);

    // Set if saving each bias frame

    ui->DarkFrameSaveBiasCheckBox->setChecked(settings->saveEachBias);

    // Set Bias directory

    ui->DarkFrameBiasDirTextEdit->clear();
    ui->DarkFrameBiasDirTextEdit->appendPlainText(settings->BiasDir);

    // Set Bias option

    ui->DarkFrameBiasOptionsComboBox->setCurrentIndex(settings->biasOption);
    if (settings->darkMethod == DARK_FRAME_METHODS::STANDARD) {
        ui->StandardTypeRadioButton->setChecked(true);
    } else {
        ui->RateTypeRadioButton->setChecked(true);
    }

    // Set Dark directory

    ui->DarkFrameDarkDirTextEdit->clear();
    ui->DarkFrameDarkDirTextEdit->appendPlainText(settings->imageDir);

    // Set combine method

    if (settings->combineMethod == 1)
        ui->DarkFrameMedianRadioButton->setChecked(true);
    else
        ui->DarkFrameMeanRadioButton->setChecked(true);

}


void DarkFrameSettingsDialog::ShowTheDialog(CCD *ccd, DARKFRAMESETTINGS *settings) {

    settingsPtr = settings;
    ccdPtr = ccd;
    SetDarkFrameSettings(settings);
    show();
}


void DarkFrameSettingsDialog::HideTheDialog() {

    hide();
}



void DarkFrameSettingsDialog::on_DarkFrame1x1RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 0);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->DarkFrameFrameSizeTextEdit->clear();
        ui->DarkFrameFrameSizeTextEdit->appendPlainText(buffer);
    }
}



void DarkFrameSettingsDialog::on_DarkFrame2x2RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 1);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->DarkFrameFrameSizeTextEdit->clear();
        ui->DarkFrameFrameSizeTextEdit->appendPlainText(buffer);
    }
}



void DarkFrameSettingsDialog::on_DarkFrame3x3RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 2);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->DarkFrameFrameSizeTextEdit->clear();
        ui->DarkFrameFrameSizeTextEdit->appendPlainText(buffer);
    }
}


