#include "autofocussettingsdialog.h"
#include "ui_autofocussettingsdialog.h"

AutoFocusSettingsDialog::AutoFocusSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AutoFocusSettingsDialog)
{
    ui->setupUi(this);
}

AutoFocusSettingsDialog::~AutoFocusSettingsDialog()
{
    delete ui;
}

void AutoFocusSettingsDialog::ShowTheDialog(AUTOFOCUSSETTINGS *settings) {

    ui->StartingOffsetSpinBox->setValue(settings->startOffsetFromCurrent);
    ui->EndingOffsetSpinBox->setValue(settings->endOffsetFromCurrent);
    ui->StepIntervalSpinBox->setValue(settings->focuserInterval);
    ui->FramesPerPointSpinBox->setValue(settings->numFramesPerPosition);
    ui->AutoFindStarsCheckBox->setChecked(settings->AutoFindStars);
    ui->FunctionTypeSpinBox->setValue(settings->FunctionType);

    settingsPtr = settings;

    show();
}

void AutoFocusSettingsDialog::on_MainButtonBox_accepted() {

    settingsPtr->startOffsetFromCurrent = ui->StartingOffsetSpinBox->value();
    settingsPtr->endOffsetFromCurrent = ui->EndingOffsetSpinBox->value();
    settingsPtr->focuserInterval = ui->StepIntervalSpinBox->value();
    settingsPtr->numFramesPerPosition = ui->FramesPerPointSpinBox->value();
    settingsPtr->AutoFindStars = ui->AutoFindStarsCheckBox->isChecked();
    settingsPtr->FunctionType = ui->FunctionTypeSpinBox->value();
}


void AutoFocusSettingsDialog::on_MainButtonBox_rejected() {

    hide();
}

