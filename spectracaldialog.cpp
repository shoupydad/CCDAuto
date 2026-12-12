#include "spectracaldialog.h"
#include "ui_spectracaldialog.h"

#include <QFileDialog>

#include "doroutines.h"
#include "externs.h"

SpectraCalDialog::SpectraCalDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SpectraCalDialog)
{
    ui->setupUi(this);
}

SpectraCalDialog::~SpectraCalDialog()
{
    delete ui;
}

void SpectraCalDialog::ShowTheDialog(SPECTRACALFRAMESETTINGS *settings) {

    calFrameSettingsSavePtr = settings;
    ccdPtr = ccd;
    SetSettings(settings);
    show();
}

void SpectraCalDialog::HideTheDialog() {

    hide();
}

void SpectraCalDialog::GetSettings(SPECTRACALFRAMESETTINGS *settings) {

    const char *buffer;

    // Get exposure time

    settings->exposureTime = ui->ExposureDoubleSpinBox->value();

    // Get type of spectra calibration frame

    if (ui->ContinuousRadioButton->isChecked()) {
        settings->calType = 1;
    } else if (ui->BrightLineRadioButton->isChecked()) {
        settings->calType = 2;
    } else {
        settings->calType = 0;
    }

    /* # frames */

    settings->numFrames = ui->NumFramesSpinBox->value();

    /* Binning */

    if (ui->Binning1x1RadioButton->isChecked()) {
        settings->binning = 0;
    } else if(ui->Binning2x2RadioButton->isChecked()) {
        settings->binning = 1;
    } else {
        settings->binning = 2;
    }

    /* ccd Frame size */

    buffer = qPrintable(ui->FrameSizeTextEdit->toPlainText());

    sscanf(buffer, "%d, %d, %d, %d", &settings->x,
           &settings->y, &settings->w, &settings->h);

    /* Save each frame? */

    settings->saveEachFrame = ui->SaveEachCalFrameCheckBox->isChecked();

    /* combine method */

    if (ui->MedianRadioButton->isChecked())
        settings->combineMethod = 1;
    else if (ui->MeanRadioButton->isChecked())
        settings->combineMethod = 2;
    else
        settings->combineMethod = 3;

    /* Get bias & dark frame options */

    settings->biasOption = ui->BiasOptionsComboBox->currentIndex();
    settings->darkOption = ui->DarkOptionsComboBox->currentIndex();
    if (ui->StandardDarkMethodRadioButton->isChecked()) {
        settings->darkMethod = DARK_FRAME_METHODS::STANDARD;
    } else {
        settings->darkMethod = DARK_FRAME_METHODS::RATE;
    }

    // Get bias & dark frame directories

    strncpy(settings->BiasDir, qPrintable(ui->BiasDirTextEdit->toPlainText()), sizeof(settings->BiasDir));
    strncpy(settings->DarkDir, qPrintable(ui->DarkDirTextEdit->toPlainText()), sizeof(settings->DarkDir));

    // Get cal frame directory

    strncpy(settings->imageDir, qPrintable(ui->CalDirTextEdit->toPlainText()), sizeof(settings->imageDir));

}

void SpectraCalDialog::SetSettings(SPECTRACALFRAMESETTINGS *settings) {

    char buffer[400];

    // Set exposure time

    ui->ExposureDoubleSpinBox->setValue(settings->exposureTime);

    // Set spectra calibration type

    if (settings->calType == 1) {
        ui->ContinuousRadioButton->setChecked(true);
    } else if (settings->calType == 2) {
        ui->BrightLineRadioButton->setChecked(true);
    }

    // Set # of Flat frames

    ui->NumFramesSpinBox->setValue(settings->numFrames);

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

    // Set if saving each cal frame

    ui->SaveEachCalFrameCheckBox->setChecked(settings->saveEachFrame);

    // Set if saving each bias frame

    ui->SaveBiasCheckBox->setChecked(settings->saveEachBias);

    // Set if saving each dark frame

    ui->SaveDarkCheckBox->setChecked(settings->saveEachDark);

    // Set Bias directory

    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(settings->BiasDir);

    // Set Bias option

    ui->BiasOptionsComboBox->setCurrentIndex(settings->biasOption);

    // Set Dark directory

    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(settings->DarkDir);

    // Set Dark option

    ui->DarkOptionsComboBox->setCurrentIndex(settings->darkOption);
    if (settings->darkMethod == DARK_FRAME_METHODS::STANDARD) {
        ui->StandardDarkMethodRadioButton->setChecked(true);
    } else {
        ui->RateDarkMethodRadioButton->setChecked(true);
    }

    // Set Cal directory

    ui->CalDirTextEdit->clear();
    ui->CalDirTextEdit->appendPlainText(settings->imageDir);

    // Set combine method

    if (settings->combineMethod == 1)
        ui->MedianRadioButton->setChecked(true);
    else if (settings->combineMethod == 2)
        ui->MeanRadioButton->setChecked(true);
    else if (settings->combineMethod == 3)
        ui->SumRadioButton->setChecked(true);

}

void SpectraCalDialog::on_OkayButton_clicked() {

    GetSettings(calFrameSettingsSavePtr);
    hide();

}


void SpectraCalDialog::on_ExecuteButton_clicked() {

    hide();
    GetSettings(calFrameSettingsSavePtr);
    DoSpectraCalFrameSeries();
}


void SpectraCalDialog::on_CancelButton_clicked() {

    hide();
}


void SpectraCalDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));

}


void SpectraCalDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraCalDialog::on_SelectCalFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Cal Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                        | QFileDialog::DontResolveSymlinks);
    ui->CalDirTextEdit->clear();
    ui->CalDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SpectraCalDialog::on_Binning1x1RadioButton_clicked() {

    char buffer[30];
    int x, y, w, h;
    if (ui->Binning1x1RadioButton->isChecked()) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 0);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}


void SpectraCalDialog::on_Binning2x2RadioButton_clicked() {

    char buffer[30];
    int x, y, w, h;
    if (ui->Binning2x2RadioButton->isChecked()) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 1);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}


void SpectraCalDialog::on_Binning3x3RadioButton_clicked() {

    char buffer[30];
    int x, y, w, h;
    if (ui->Binning3x3RadioButton->isChecked()) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 2);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}

