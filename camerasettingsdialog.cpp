#include "camerasettingsdialog.h"
#include "ui_camerasettingsdialog.h"
#include "types.h"
#include "externs.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

CameraSettingsDialog::CameraSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CameraSettingsDialog)
{
    ui->setupUi(this);

    // Set defined camera names in combo boxes

    ui->ImagingCCDComboBox->clear();
    ui->SpectroCCDComboBox->clear();
    ui->TrackingCCDComboBox->clear();
    for (int i=0; i<CAMERA_MODELS_DEFINED::LAST; i++) {
        ui->ImagingCCDComboBox->addItem(mainWindow->DefinedCameraNames[i]);
        ui->SpectroCCDComboBox->addItem(mainWindow->DefinedCameraNames[i]);
        ui->TrackingCCDComboBox->addItem(mainWindow->DefinedCameraNames[i]);
    }
}

CameraSettingsDialog::~CameraSettingsDialog()
{
    delete ui;
}


void CameraSettingsDialog::on_CameraSettingsDialogOkayButton_clicked() {

    int index;

    index = ui->ImagingCCDComboBox->currentIndex();
    switch (index) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            strncpy(ccdSettings.ImagingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.ImagingType)-1);
            strncpy(ccdSettings.ImagingPort, SBIG_STF_8300_CCD_PORT, sizeof(ccdSettings.ImagingPort)-1);
            ccdSettings.ImagingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            strncpy(ccdSettings.ImagingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.ImagingType)-1);
            strncpy(ccdSettings.ImagingPort, ZWO_ASI2600MM_PORT, sizeof(ccdSettings.ImagingPort)-1);
            ccdSettings.ImagingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            strncpy(ccdSettings.ImagingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.ImagingType)-1);
            strncpy(ccdSettings.ImagingPort, STARLIGHTXPRESSCCD_SX694_PORT, sizeof(ccdSettings.ImagingPort)-1);
            ccdSettings.ImagingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            strncpy(ccdSettings.ImagingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.ImagingType)-1);
            strncpy(ccdSettings.ImagingPort, ZWO_ASI220MM_MINI_PORT, sizeof(ccdSettings.ImagingPort)-1);
            ccdSettings.ImagingMake = index;
            break;
        default:
            mainWindow->StatusPrint("*** Warning - Invalid image camera choice... (on_CameraSettingsDialogOkayButton)");
            break;
    }

    index = ui->SpectroCCDComboBox->currentIndex();
    switch (index) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            strncpy(ccdSettings.SpectroType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.SpectroType)-1);
            strncpy(ccdSettings.SpectroPort, SBIG_STF_8300_CCD_PORT, sizeof(ccdSettings.SpectroPort)-1);
            ccdSettings.SpectroMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            strncpy(ccdSettings.SpectroType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.SpectroType)-1);
            strncpy(ccdSettings.SpectroPort, ZWO_ASI2600MM_PORT, sizeof(ccdSettings.SpectroPort)-1);
            ccdSettings.SpectroMake = index;
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            strncpy(ccdSettings.SpectroType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.SpectroType)-1);
            strncpy(ccdSettings.SpectroPort, STARLIGHTXPRESSCCD_SX694_PORT, sizeof(ccdSettings.SpectroPort)-1);
            ccdSettings.SpectroMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            strncpy(ccdSettings.SpectroType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.SpectroType)-1);
            strncpy(ccdSettings.SpectroPort, ZWO_ASI220MM_MINI_PORT, sizeof(ccdSettings.SpectroPort)-1);
            ccdSettings.SpectroMake = index;
            break;
        default:
            mainWindow->StatusPrint("*** Warning - Invalid spectro camera choice... (on_CameraSettingsDialogOkayButton)");
            break;
    }

    index = ui->TrackingCCDComboBox->currentIndex();
    switch (index) {
        case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
            strncpy(ccdSettings.TrackingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.TrackingType)-1);
            strncpy(ccdSettings.TrackingPort, SBIG_STF_8300_CCD_PORT, sizeof(ccdSettings.TrackingPort)-1);
            ccdSettings.TrackingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
            strncpy(ccdSettings.TrackingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.TrackingType)-1);
            strncpy(ccdSettings.TrackingPort, ZWO_ASI2600MM_PORT, sizeof(ccdSettings.TrackingPort)-1);
            ccdSettings.TrackingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
            strncpy(ccdSettings.TrackingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.TrackingType)-1);
            strncpy(ccdSettings.TrackingPort, STARLIGHTXPRESSCCD_SX694_PORT, sizeof(ccdSettings.TrackingPort)-1);
            ccdSettings.TrackingMake = index;
            break;
        case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
            strncpy(ccdSettings.TrackingType, mainWindow->DefinedCameraNames[index], sizeof(ccdSettings.TrackingType)-1);
            strncpy(ccdSettings.TrackingPort, ZWO_ASI220MM_MINI_PORT, sizeof(ccdSettings.TrackingPort)-1);
            ccdSettings.TrackingMake = index;
            break;
        default:
            mainWindow->StatusPrint("*** Warning - Invalid image camera choice... (on_CameraSettingsDialogOkayButton)");
            break;
        }

    hide();
}


void CameraSettingsDialog::on_CameraSettingsDialogCancelButton_clicked() {

    hide();
}


void CameraSettingsDialog::ShowTheDialog() {

    ui->ImagingCCDComboBox->setCurrentIndex(ImagingCCD.make);
    ui->SpectroCCDComboBox->setCurrentIndex(SpectroCCD.make);
    ui->TrackingCCDComboBox->setCurrentIndex(TrackingCCD.make);

    show();
}


void CameraSettingsDialog::HideTheDialog() {

    hide();
}

