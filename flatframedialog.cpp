#include "flatframedialog.h"
#include "ui_flatframedialog.h"
#include "externs.h"
#include <QFileDialog>
#include "doroutines.h"

FlatFrameDialog::FlatFrameDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::FlatFrameDialog)
{
    ui->setupUi(this);
}

FlatFrameDialog::~FlatFrameDialog()
{
    delete ui;
}


void FlatFrameDialog::ShowTheDialog(FLATFRAMESETTINGS *settings) {

    flatFrameSettingsSavePtr = settings;
    SetFlatFrameSettings(settings);
    show();
}


void FlatFrameDialog::on_OkayButton_clicked() {

    GetFlatFrameSettings(flatFrameSettingsSavePtr);
    hide();
}


void FlatFrameDialog::on_ExecuteButton_clicked() {

    hide();
    GetFlatFrameSettings(flatFrameSettingsSavePtr);
    DoFlatFrameSeries();
}

void FlatFrameDialog::on_CancelButton_clicked() {

    hide();
}


void FlatFrameDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void FlatFrameDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void FlatFrameDialog::on_SelectFlatFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Flat Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void FlatFrameDialog::SetFlatFrameSettings(FLATFRAMESETTINGS *settings) {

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

    // Set # of Flat frames

    ui->NumFramesSpinBox->setValue(settings->numFrames);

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

    // Set if saving each Flat frame

    ui->SaveEachFlatFrameCheckBox->setChecked(settings->saveEachFrame);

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
    if (flatFrameSettings.darkMethod == DARK_FRAME_METHODS::STANDARD) {
        ui->StandardDarkMethodRadioButton->setChecked(true);
    } else {
        ui->RateDarkMethodRadioButton->setChecked(true);
    }

    // Set Flat directory

    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(settings->imageDir);

    // Set combine method

    if (settings->combineMethod == 1)
        ui->MedianRadioButton->setChecked(true);
    else if (settings->combineMethod == 2)
        ui->MeanRadioButton->setChecked(true);
    else if (settings->combineMethod == 3)
        ui->SumRadioButton->setChecked(true);

}


void FlatFrameDialog::GetFlatFrameSettings(FLATFRAMESETTINGS *settings) {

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

    /* # frames */

    settings->numFrames = ui->NumFramesSpinBox->value();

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

    /* Save each frame? */

    settings->saveEachFrame = ui->SaveEachFlatFrameCheckBox->isChecked();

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

    // Get flat frame directory

    strncpy(settings->imageDir, qPrintable(ui->FlatDirTextEdit->toPlainText()), sizeof(settings->imageDir));
}


void FlatFrameDialog::on_Binning1x1RadioButton_clicked(bool checked) {

    char buffer[80];
    int binning, x, y, width, height;

    if (checked) {
        binning = 0;
        GetCCDFrameSettings(ccd, &x, &y, &width, &height, binning);
        sprintf(buffer, "%d, %d, %d, %d", x, y, width, height);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}

void FlatFrameDialog::on_Binning2x2RadioButton_clicked(bool checked) {

    char buffer[80];
    int binning, x, y, width, height;

    if (checked) {
        binning = 1;
        GetCCDFrameSettings(ccd, &x, &y, &width, &height, binning);
        sprintf(buffer, "%d, %d, %d, %d", x, y, width, height);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}

void FlatFrameDialog::on_Binning3x3RadioButton_clicked(bool checked) {

    char buffer[80];
    int binning, x, y, width, height;

    if (checked) {
        binning = 2;
        GetCCDFrameSettings(ccd, &x, &y, &width, &height, binning);
        sprintf(buffer, "%d, %d, %d, %d", x, y, width, height);
        ui->FrameSizeTextEdit->clear();
        ui->FrameSizeTextEdit->appendPlainText(buffer);
    }
}
