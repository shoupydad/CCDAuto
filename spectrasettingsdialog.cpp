#include "spectrasettingsdialog.h"
#include "ui_spectrasettingsdialog.h"
#include "externs.h"

SpectraSettingsDialog::SpectraSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SpectraSettingsDialog)
{
    ui->setupUi(this);
}

SpectraSettingsDialog::~SpectraSettingsDialog()
{
    delete ui;
}


void SpectraSettingsDialog::ShowTheDialog() {

    SetTheSettings(&spectraSettings);
    show();
}


void SpectraSettingsDialog::on_MainButtonBox_accepted() {

    GetTheSettings(&spectraSettings);
}


void SpectraSettingsDialog::on_MainButtonBox_rejected() {

    hide();
}


void SpectraSettingsDialog::GetTheSettings(SPECTRASETTINGS *settings) {

    if (ui->HorizontalRadioButton->isChecked()) {
        settings->DispAxis = 1;
    } else {
        settings->DispAxis = 2;
    }

    settings->isCalContinuousImage = ui->CalContRadioButton->isChecked();
    settings->isCalBrightLineImage = ui->CalBLRadioButton->isChecked();
    settings->isObjectImage = ui->ObjectRadioButton->isChecked();
    settings->defaultApWidth = ui->APWidthSpinBox->value();
    settings->minWavelengthGuess = ui->MinWavelengthDoubleSpinBox->value();
    settings->dispersionGuess = ui->DispersionDoubleSpinBox->value();
    settings->Echelle = ui->EchelleCheckBox->isChecked();
    settings->minPeakAp = ui->MinPeakForApSpinBox->value();
    settings->RemoveHotPixels = ui->RemoveHotPixsCheckBox->isChecked();
}


void SpectraSettingsDialog::SetTheSettings(SPECTRASETTINGS *settings) {

    ui->CalContRadioButton->setChecked(settings->isCalContinuousImage);
    ui->CalBLRadioButton->setChecked(settings->isCalBrightLineImage);
    ui->ObjectRadioButton->setChecked(settings->isObjectImage);
    ui->APWidthSpinBox->setValue(settings->defaultApWidth);
    ui->MinWavelengthDoubleSpinBox->setValue(settings->minWavelengthGuess);
    ui->DispersionDoubleSpinBox->setValue(settings->dispersionGuess);
    if (settings->DispAxis == 1) {
        ui->HorizontalRadioButton->setChecked(true);
    } else
        ui->VerticalRadioButton->setChecked(true);
    ui->EchelleCheckBox->setChecked(settings->Echelle);
    ui->MinPeakForApSpinBox->setValue(settings->minPeakAp);
    ui->RemoveHotPixsCheckBox->setChecked(settings->RemoveHotPixels);
}

