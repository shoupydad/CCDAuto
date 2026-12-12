#include "seriessettingsdialog.h"
#include "ui_seriessettingsdialog.h"
#include <QFileDialog>
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

SeriesSettingsDialog::SeriesSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SeriesSettingsDialog)
{
    ui->setupUi(this);
}

SeriesSettingsDialog::~SeriesSettingsDialog()
{
    delete ui;
}


void SeriesSettingsDialog::ShowTheDialog(CCD *ccd, SERIESSETTINGS *settings) {

    settingsPtr = settings;
    ccdPtr = ccd;
    SetSeriesSettings(settings);
    show();
}


void SeriesSettingsDialog::HideTheDialog() {

    hide();
}

void SeriesSettingsDialog::on_OkayButton_clicked() {

    GetSeriesSettings(settingsPtr);
    hide();
}

void SeriesSettingsDialog::on_CancelButton_clicked() {

    hide();
}

void SeriesSettingsDialog::on_ExecuteButton_clicked() {

    GetSeriesSettings(settingsPtr);
    hide();
    ExposeSeriesFrames();
}

void SeriesSettingsDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SeriesSettingsDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SeriesSettingsDialog::on_SelectFlatFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Flat Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SeriesSettingsDialog::on_SelectImageFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->ImageDirTextEdit->clear();
    ui->ImageDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SeriesSettingsDialog::GetSeriesSettings(SERIESSETTINGS *settings) {

    const char *buffer;

    // Get exposure times for each filter & if used

    settings->filterSeq.Use[BFILTERNUM] = ui->BCheckBox->isChecked();
    settings->filterSeq.exposures[BFILTERNUM] = ui->BExposureDoubleSpinBox->value();

    settings->filterSeq.Use[VFILTERNUM] = ui->VCheckBox->isChecked();
    settings->filterSeq.exposures[VFILTERNUM] = ui->VExposureDoubleSpinBox->value();

    settings->filterSeq.Use[RFILTERNUM] = ui->RCheckBox->isChecked();
    settings->filterSeq.exposures[RFILTERNUM] = ui->RExposureDoubleSpinBox->value();

    settings->filterSeq.Use[IFILTERNUM] = ui->ICheckBox->isChecked();
    settings->filterSeq.exposures[IFILTERNUM] = ui->IExposureDoubleSpinBox->value();

    settings->filterSeq.Use[HFILTERNUM] = ui->HCheckBox->isChecked();
    settings->filterSeq.exposures[HFILTERNUM] = ui->HExposureDoubleSpinBox->value();

    settings->filterSeq.Use[CFILTERNUM] = ui->CCheckBox->isChecked();
    settings->filterSeq.exposures[CFILTERNUM] = ui->CExposureDoubleSpinBox->value();

    /* Which ccd */

    if (ui->ImagingCCDRadioButton->isChecked()) {
        settings->whichCCD = 0;
    } else {
        settings->whichCCD = 1;
    }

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

    /* Check Validity of frame settings */

    int b = settingsPtr->binning;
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
    strncpy(settings->imageDir, qPrintable(ui->ImageDirTextEdit->toPlainText()), sizeof(settings->imageDir));

    // Get auto bump state

    settings->AutoBumpScope = ui->AutoBumpCheckBox->isChecked();

    // Get Series timing

    settings->duration = ui->DurationDoubleSpinBox->value();
    settings->interval = ui->IntervalDoubleSpinBox->value();
    settings->startHours = ui->StartUTSpinBox->value();
    settings->StartSeriesASAP = ui->StartASAPCheckBox->isChecked();
    settings->startSeqNum = ui->StartSeqNumSpinBox->value();

    // Get Misc. stuff

    settings->CloseObservatoryWhenDone = ui->CloseObservatoryCheckBox->isChecked();
    settings->SaveRawImages = ui->SaveRawImagesCheckBox->isChecked();
    strncpy(settings->objectName, qPrintable(ui->ObjectNameTextEdit->toPlainText()), sizeof(settings->objectName));
 }


void SeriesSettingsDialog::SetSeriesSettings(SERIESSETTINGS *settings) {

    double exp;
    char buffer[80];

    // Set exposure time for each selected filter

    ui->BCheckBox->setChecked(settings->filterSeq.Use[BFILTERNUM]);
    exp = settings->filterSeq.exposures[BFILTERNUM];
    ui->BExposureDoubleSpinBox->setValue(exp);

    ui->VCheckBox->setChecked(settings->filterSeq.Use[VFILTERNUM]);
    exp = settings->filterSeq.exposures[VFILTERNUM];
    ui->VExposureDoubleSpinBox->setValue(exp);

    ui->RCheckBox->setChecked(settings->filterSeq.Use[RFILTERNUM]);
    exp = settings->filterSeq.exposures[RFILTERNUM];
    ui->RExposureDoubleSpinBox->setValue(exp);

    ui->ICheckBox->setChecked(settings->filterSeq.Use[IFILTERNUM]);
    exp = settings->filterSeq.exposures[IFILTERNUM];
    ui->IExposureDoubleSpinBox->setValue(exp);

    ui->HCheckBox->setChecked(settings->filterSeq.Use[HFILTERNUM]);
    exp = settings->filterSeq.exposures[HFILTERNUM];
    ui->HExposureDoubleSpinBox->setValue(exp);

    ui->CCheckBox->setChecked(settings->filterSeq.Use[CFILTERNUM]);
    exp = settings->filterSeq.exposures[CFILTERNUM];
    ui->CExposureDoubleSpinBox->setValue(exp);

    // Set frame size

    sprintf(buffer, "%i, %i, %i, %i", settings->x, settings->y, settings->w, settings->h);
    ui->FrameSizeTextEdit->clear();
    ui->FrameSizeTextEdit->appendPlainText(buffer);

    // Set which ccd

    if (settings->whichCCD == 0)
        ui->ImagingCCDRadioButton->setChecked(true);
    else
        ui->TrackingCCDRadioButton->setChecked(true);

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

    // Set Image directory

    ui->ImageDirTextEdit->setPlainText(settings->imageDir);

    // Set timing settings

    ui->StartUTSpinBox->setValue(settings->startHours);
    ui->DurationDoubleSpinBox->setValue(settings->duration);
    ui->IntervalDoubleSpinBox->setValue(settings->interval);
    ui->StartASAPCheckBox->setChecked(settings->StartSeriesASAP);
    ui->StartSeqNumSpinBox->setValue(settings->startSeqNum);

    // Set Misc. settings

    ui->CloseObservatoryCheckBox->setChecked(settings->CloseObservatoryWhenDone);
    ui->SaveRawImagesCheckBox->setChecked(settings->SaveRawImages);
    ui->AutoBumpCheckBox->setChecked(settings->AutoBumpScope);
    ui->ObjectNameTextEdit->setPlainText(settings->objectName);
}


void SeriesSettingsDialog::on_Binning1x1RadioButton_clicked(bool checked) {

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


void SeriesSettingsDialog::on_Binning2x2RadioButton_clicked(bool checked) {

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


void SeriesSettingsDialog::on_Binning3x3RadioButton_clicked(bool checked) {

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

