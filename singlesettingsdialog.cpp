#include "singlesettingsdialog.h"
#include "ui_singlesettingsdialog.h"
#include "externs.h"
#include "mainwindow.h"
#include "doroutines.h"
#include <QFileDialog>

extern MainWindow *mainWindow;

SingleSettingsDialog::SingleSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SingleSettingsDialog)
{
    ui->setupUi(this);
}

SingleSettingsDialog::~SingleSettingsDialog()
{
    delete ui;
}

void SingleSettingsDialog::on_CloseButton_clicked() {

    hide();
    GetSingleSettings();
}

void SingleSettingsDialog::on_ExecuteButton_clicked() {

    hide();
    GetSingleSettings();
    RunMainIteration(0.5);
    ExposeSingleFrame(CURRENTIMAGEWINDOW);
}

void SingleSettingsDialog::on_CancelButton_clicked() {

    hide();
}

void SingleSettingsDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->setPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SingleSettingsDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->setPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SingleSettingsDialog::on_SelectFlatFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Flat Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->FlatDirTextEdit->setPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void SingleSettingsDialog::on_SelectImageFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->ImageDirTextEdit->setPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void SingleSettingsDialog::SetImagingCCDRadioButton(bool state) {

    ui->ImagingCCDRadioButton->setChecked(state);
}


bool SingleSettingsDialog::GetImagingCCDRadioButton() {

    return ui->ImagingCCDRadioButton->isChecked();
}


void SingleSettingsDialog::SetWhichBinningRadioButton(int binning) {

    char Message[160];

    switch (binning) {
        case 1:
            ui->Binning1x1RadioButton->setChecked(true);
        break;
        case 2:
            ui->Binning2x2RadioButton->setChecked(true);
        break;
        case 3:
            ui->Binning3x3RadioButton->setChecked(true);
        break;
    default:
        sprintf(Message, "*** Warning - Bad binning value of %d (SetWhichBinningRadioButton",
                binning);
        mainWindow->StatusPrint(Message);
        break;
    }
}


int SingleSettingsDialog::GetWhichBinningRadioButton() {

    if (ui->Binning1x1RadioButton->isChecked()) return 0;
    if (ui->Binning2x2RadioButton->isChecked()) return 1;
    if (ui->Binning3x3RadioButton->isChecked()) return 2;

    return 0;
}


void SingleSettingsDialog::SetBiasOptionComboBox(int option) {

    ui->BiasOptionsComboBox->setCurrentIndex(option);
}


int SingleSettingsDialog::GetBiasOptionComboBox() {

    return ui->BiasOptionsComboBox->currentIndex();
}


void SingleSettingsDialog::SetDarkOptionComboBox(int option) {

    ui->DarkOptionsComboBox->setCurrentIndex(option);
}


int SingleSettingsDialog::GetDarkOptionComboBox() {

    return ui->DarkOptionsComboBox->currentIndex();
}

void SingleSettingsDialog::SetDarkMethod(DARK_FRAME_METHODS method) {

    if (method == DARK_FRAME_METHODS::STANDARD) {
        ui->StandardDarkMethodRadioButton->setChecked(true);
    } else {
        ui->RateDarkMethodRadioButton->setChecked(true);
    }
}

DARK_FRAME_METHODS SingleSettingsDialog::GetDarkMethod() {

    DARK_FRAME_METHODS method;

    if (ui->StandardDarkMethodRadioButton->isChecked()) {
        method = DARK_FRAME_METHODS::STANDARD;
    } else {
        method = DARK_FRAME_METHODS::RATE;
    }
    return method;
}


void SingleSettingsDialog::SetFlatOptionComboBox(int option) {

    ui->FlatOptionsComboBox->setCurrentIndex(option);
}


int SingleSettingsDialog::GetFlatOptionComboBox() {

    return ui->FlatOptionsComboBox->currentIndex();
}


void SingleSettingsDialog::GetBiasDirTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->BiasDirTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetBiasDirTextEdit(const char *text) {

    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::GetDarkDirTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->DarkDirTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetDarkDirTextEdit(const char *text) {

    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::GetFlatDirTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->FlatDirTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetFlatDirTextEdit(const char *text) {

    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::ShowTheDialog() {

    show();
}


void SingleSettingsDialog::HideTheDialog() {

    hide();
}


void SingleSettingsDialog::SetSingleSettings() {

    char buffer[80];

    /* exposure time */

    SetExposureSpinBox(singleSettings.exposureTime);

       /* Which ccd (don't have ccd with two chips) */

    ui->TrackingCCDRadioButton->hide();
    SetImagingCCDRadioButton(true);

       /* Binning */

    SetWhichBinningRadioButton(singleSettings.binning+1);

       /* ccd Frame size */

    GetCCDFrameSettings(ccd, &singleSettings.x, &singleSettings.y,
        &singleSettings.w, &singleSettings.h, singleSettings.binning);
    sprintf(buffer, "%d, %d, %d, %d", singleSettings.x, singleSettings.y, singleSettings.w,
            singleSettings.h);
    SetFrameTextEdit(buffer);

    /* Set bias frame option */

    SetBiasOptionComboBox(singleSettings.biasOption);
    SetBiasDirTextEdit(singleSettings.BiasDir);

    /* Set dark frame option */

    SetDarkOptionComboBox(singleSettings.darkOption);
    SetDarkDirTextEdit(singleSettings.DarkDir);
    SetDarkMethod(singleSettings.darkMethod);

       /* Set flat frame option */

    SetFlatOptionComboBox(singleSettings.flatOption);
    SetFlatDirTextEdit(singleSettings.FlatDir);

       /* Object Name */

    SetObjectNameTextEdit(singleSettings.ObjectName);

       /* Image Directory */

    SetImageDirTextEdit(singleSettings.ImageDir);
}


void SingleSettingsDialog::GetSingleSettings() {

    char buffer[80];

    /* exposure time */

    singleSettings.exposureTime = GetExposureSpinBox();

    /* Which ccd */


    /* Binning */

    singleSettings.binning = GetWhichBinningRadioButton();

    /* ccd Frame size */

    GetFrameTextEdit(buffer, sizeof(buffer));
    sscanf(buffer, "%d, %d, %d, %d", &singleSettings.x,
        &singleSettings.y, &singleSettings.w, &singleSettings.h);

    /* Check Validity of frame settings */

    int b = singleSettings.binning;
    if ((singleSettings.x < 0) || (singleSettings.x >= ccd->info.readoutInfo[b].width) ||
        (singleSettings.y < 0) || (singleSettings.y >= ccd->info.readoutInfo[b].height) ||
        (singleSettings.h < 1) || (singleSettings.h > ccd->info.readoutInfo[b].height) ||
        (singleSettings.w < 1) || (singleSettings.w > ccd->info.readoutInfo[b].width)) {
        char buffer[160];
        sprintf(buffer, "*** Warning - Invalid frame settings(x,y,w,h): %d, %d, %d, %d\n",
           singleSettings.x, singleSettings.y, singleSettings.w, singleSettings.h);
        mainWindow->StatusPrint(buffer);
    }

    /* Get bias frame option */

    singleSettings.biasOption = GetBiasOptionComboBox();
    GetBiasDirTextEdit(singleSettings.BiasDir, sizeof(singleSettings.BiasDir));

    /* Get dark frame option */

    singleSettings.darkOption = GetDarkOptionComboBox();
    GetDarkDirTextEdit(singleSettings.DarkDir, sizeof(singleSettings.DarkDir));
    singleSettings.darkMethod = GetDarkMethod();

    /* Get flat frame option */

    singleSettings.flatOption = GetFlatOptionComboBox();
    GetFlatDirTextEdit(singleSettings.FlatDir, sizeof(singleSettings.FlatDir));

    /* Object Name */

    GetObjectNameTextEdit(singleSettings.ObjectName, sizeof(singleSettings.ObjectName));

    /* Image Directory */

    GetImageDirTextEdit(singleSettings.ImageDir, sizeof(singleSettings.ImageDir));
}


void SingleSettingsDialog::GetFrameTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->FrameSizeTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetFrameTextEdit(const char *text) {

    ui->FrameSizeTextEdit->clear();
    ui->FrameSizeTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::SetObjectNameTextEdit(const char *text) {

    ui->ObjectNameTextEdit->clear();
    ui->ObjectNameTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::GetObjectNameTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ObjectNameTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetImageDirTextEdit(const char *text) {

    ui->ImageDirTextEdit->clear();
    ui->ImageDirTextEdit->appendPlainText(text);
}


void SingleSettingsDialog::GetImageDirTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ImageDirTextEdit->toPlainText()), len);
}


void SingleSettingsDialog::SetExposureSpinBox(double exposure) {

    ui->ExposureDoubleSpinBox->setValue(exposure);
}


double SingleSettingsDialog::GetExposureSpinBox() {

    return ui->ExposureDoubleSpinBox->value();
}

void SingleSettingsDialog::on_Binning1x1RadioButton_clicked(bool checked) {

    char buffer[80];

    if (checked) {
        singleSettings.binning = 0;
        GetCCDFrameSettings(ccd, &singleSettings.x, &singleSettings.y,
            &singleSettings.w, &singleSettings.h, singleSettings.binning);
        sprintf(buffer, "%d, %d, %d, %d", singleSettings.x, singleSettings.y, singleSettings.w,
                singleSettings.h);
        SetFrameTextEdit(buffer);
    }

}

void SingleSettingsDialog::on_Binning2x2RadioButton_clicked(bool checked) {

    char buffer[80];

    if (checked) {
        singleSettings.binning = 1;
        GetCCDFrameSettings(ccd, &singleSettings.x, &singleSettings.y,
            &singleSettings.w, &singleSettings.h, singleSettings.binning);
        sprintf(buffer, "%d, %d, %d, %d", singleSettings.x, singleSettings.y, singleSettings.w,
                singleSettings.h);
        SetFrameTextEdit(buffer);
    }
}

void SingleSettingsDialog::on_Binning3x3RadioButton_clicked(bool checked) {

    char buffer[80];

    if (checked) {
        singleSettings.binning = 2;
        GetCCDFrameSettings(ccd, &singleSettings.x, &singleSettings.y,
            &singleSettings.w, &singleSettings.h, singleSettings.binning);
        sprintf(buffer, "%d,%d,%d,%d", singleSettings.x, singleSettings.y, singleSettings.w,
                singleSettings.h);
        SetFrameTextEdit(buffer);
    }
}

void SingleSettingsDialog::on_UseROICheckBox_clicked(bool checked) {

    char buffer[80];

    if (checked) {
        if (! currentImageWindow->ROIBox.isValid()) {
            mainWindow->StatusPrint("*** Warning - ROI box is not valid. Need to define it before using it.");
            return;
        }
        singleSettings.x = currentImageWindow->ROIBox.left();
        singleSettings.y = currentImageWindow->ROIBox.bottom();
        singleSettings.w = currentImageWindow->ROIBox.width();
        singleSettings.h = currentImageWindow->ROIBox.height();
        sprintf(buffer, "%d, %d, %d, %d", singleSettings.x, singleSettings.y, singleSettings.w, singleSettings.h);
        SetFrameTextEdit(buffer);
    } else {
        GetCCDFrameSettings(ccd,&singleSettings.x,&singleSettings.y,
                             &singleSettings.w,&singleSettings.h,
                             singleSettings.binning);
    }
}

