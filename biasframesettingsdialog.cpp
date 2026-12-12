#include "biasframesettingsdialog.h"
#include "ui_biasframesettingsdialog.h"
#include <QFileDialog>
#include "doroutines.h"
#include "mainwindow.h"
#include "externs.h"

extern MainWindow *mainWindow;

BiasFrameSettingsDialog::BiasFrameSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::BiasFrameSettingsDialog)
{
    ui->setupUi(this);
}

BiasFrameSettingsDialog::~BiasFrameSettingsDialog()
{
    delete ui;
}

void BiasFrameSettingsDialog::on_OkayButton_clicked() {

    GetBiasSettings(settingsPtr);
    hide();
}

void BiasFrameSettingsDialog::on_CancelButton_clicked() {

    hide();
}

void BiasFrameSettingsDialog::on_ExecuteButton_clicked() {

    GetBiasSettings(settingsPtr);
    hide();
    mainWindow->SetCurrentSeriesStatusLabel("Doing bias frames");
    DoBiasFrameSeries();
    mainWindow->SetCurrentSeriesStatusLabel("Finished bias frames");
}


void BiasFrameSettingsDialog::on_SelectFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->setPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void BiasFrameSettingsDialog::ShowTheDialog(CCD *ccd, BIASFRAMESETTINGS *settings) {

    ccdPtr = ccd;
    SetBiasSettings(settings);
    settingsPtr = settings;
    show();
}


void BiasFrameSettingsDialog::SetBiasSettings(BIASFRAMESETTINGS *settings) {

    char buffer[80];
    ui->ExposureDoubleSpinBox->setValue(settings->exposureTime);
    ui->NumFramesspinBox->setValue(settings->numFrames);
    GetCCDFrameSettings(ccdPtr, &settings->x, &settings->y,
        &settings->w, &settings->h, settings->binning);
    sprintf(buffer, "%i, %i, %i, %i", settings->x, settings->y, settings->w, settings->h);
    ui->FrameSizeTextEdit->clear();
    ui->FrameSizeTextEdit->appendPlainText(buffer);
    if (settings->whichCCD == 0)
        ui->ImagingCCDRadioButton->setChecked(true);
    else
        ui->TrackingCCDRadioButton->setChecked(true);
    if (settings->binning == 0)
        ui->Binning1x1RadioButton->setChecked(true);
    else if (settings->binning == 1)
        ui->Binning2x2RadioButton->setChecked(true);
    else
        ui->Binning3x3RadioButton->setChecked(true);
    ui->SaveEachFrameCheckBox->setChecked(settings->saveEachFrame);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(settings->imageDir);
    if (settings->combineMethod == 1)
        ui->MedianRadioButton->setChecked(true);
    else
        ui->MeanRadioButton->setChecked(true);
}


void BiasFrameSettingsDialog::GetBiasSettings(BIASFRAMESETTINGS *settings) {

    char buffer[80];

    settings->exposureTime = ui->ExposureDoubleSpinBox->value();
    settings->numFrames = ui->NumFramesspinBox->value();
    strncpy(buffer, qPrintable(ui->FrameSizeTextEdit->toPlainText()), sizeof(buffer)-1);
    sscanf(buffer, "%i, %i, %i, %i", &settings->x, &settings->y, &settings->w, &settings->h);
    if (ui->ImagingCCDRadioButton->isChecked())
        settings->whichCCD = 0;
    else
        settings->whichCCD = 1;
    if (ui->Binning1x1RadioButton->isChecked())
        settings->binning = 0;
    else if (ui->Binning2x2RadioButton->isChecked())
        settings->binning = 1;
    else
        settings->binning = 2;
    if (ui->MedianRadioButton->isChecked())
        settings->combineMethod = 1;
    else
        settings->combineMethod = 2;
    settings->saveEachFrame = ui->SaveEachFrameCheckBox->isChecked();
    strncpy(settings->imageDir, qPrintable(ui->BiasDirTextEdit->toPlainText()), sizeof(settings->imageDir)-1);
}

void BiasFrameSettingsDialog::on_Binning1x1RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 0);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}



void BiasFrameSettingsDialog::on_Binning2x2RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 1);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}



void BiasFrameSettingsDialog::on_Binning3x3RadioButton_clicked(bool checked) {

    char buffer[30];
    int x, y, w, h;
    if (checked) {
        GetCCDFrameSettings(ccdPtr, &x, &y, &w, &h, 2);
        sprintf(buffer, "%i, %i, %i, %i", x, y, w, h);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}
