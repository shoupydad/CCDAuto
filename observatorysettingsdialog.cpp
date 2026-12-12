#include "observatorysettingsdialog.h"
#include "ui_observatorysettingsdialog.h"
#include "externs.h"

ObservatorySettingsDialog::ObservatorySettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ObservatorySettingsDialog)
{
    ui->setupUi(this);
}


ObservatorySettingsDialog::~ObservatorySettingsDialog()
{
    delete ui;
}


void ObservatorySettingsDialog::on_ObservatorySettingsDialogOkayButton_clicked() {

    char buffer[80];

    strncpy(settingsSavePtr->name, qPrintable(ui->ObservatoryNameTextEdit->toPlainText()),
            sizeof(settingsSavePtr->name));
    strncpy(settingsSavePtr->Observer, qPrintable(ui->ObserverNameTextEdit->toPlainText()),
            sizeof(settingsSavePtr->Observer));
    strncpy(settingsSavePtr->Project, qPrintable(ui->ObserverProjectTextEdit->toPlainText()),
            sizeof(settingsSavePtr->Project));
    settingsSavePtr->ScopeNumber = ui->ObservatorySettingsScopeComboBox->currentIndex();
    strncpy(buffer, qPrintable(ui->ObservatoryLatTextEdit->toPlainText()), sizeof(buffer));
    sscanf(buffer, "%lf", &settingsSavePtr->latitude);
    strncpy(buffer, qPrintable(ui->ObservatoryLongTextEdit->toPlainText()), sizeof(buffer));
    sscanf(buffer, "%lf", &settingsSavePtr->longitude);
    strncpy(buffer, qPrintable(ui->ObservatoryTimezoneTextEdit->toPlainText()), sizeof(buffer));
    sscanf(buffer, "%d", &settingsSavePtr->TimeZone);
    memcpy(&settingsSavePtr->scope, &ScopeList[settingsSavePtr->ScopeNumber], sizeof(settingsSavePtr->scope));
    hide();
    return;
}


void ObservatorySettingsDialog::on_ObservatorySettingsDialogCancelButton_clicked() {

    hide();
}


void ObservatorySettingsDialog::ShowThisDialog(OBSSETTINGS *settings) {

    char buffer[80];

    settingsSavePtr = settings;
    ui->ObservatoryNameTextEdit->clear();
    ui->ObservatoryNameTextEdit->appendPlainText(settings->name);
    sprintf(buffer, "%10.6lf", settings->latitude);
    ui->ObservatoryLatTextEdit->clear();
    ui->ObservatoryLatTextEdit->appendPlainText(buffer);
    sprintf(buffer, "%10.6lf", settings->longitude);
    ui->ObservatoryLongTextEdit->clear();
    ui->ObservatoryLongTextEdit->appendPlainText(buffer);
    sprintf(buffer, "%6.1lf", settings->elevation);
    ui->ObservatoryElevationTextEdit->clear();
    ui->ObservatoryElevationTextEdit->appendPlainText(buffer);
    ui->ObserverNameTextEdit->clear();
    ui->ObserverNameTextEdit->appendPlainText(settings->Observer);
    ui->ObserverProjectTextEdit->clear();
    ui->ObserverProjectTextEdit->appendPlainText(settings->Project);
    ui->ObservatorySettingsScopeComboBox->setCurrentIndex(settings->ScopeNumber);
    sprintf(buffer, "%lf", settings->scope.PrimaryDia);
    ui->ScopePrimaryDiaLabel->setText(buffer);
    sprintf(buffer, "%lf", settings->scope.FocalRatio);
    ui->ScopeFocalRatioLabel->setText(buffer);
    sprintf(buffer, "%i", settings->TimeZone);
    ui->ObservatoryTimezoneTextEdit->clear();
    ui->ObservatoryTimezoneTextEdit->appendPlainText(buffer);

    ui->ObservatorySettingsScopeComboBox->clear();
    for (int i=0; i<MAX_NUM_SCOPES; i++) {
        if (strlen(ScopeList[i].name) > 0)
            ui->ObservatorySettingsScopeComboBox->addItem(ScopeList[i].name);
    }


    this->exec();
    return;
}


void ObservatorySettingsDialog::HideThisDialog() {

    hide();
}


void ObservatorySettingsDialog::on_ObservatorySettingsScopeComboBox_currentIndexChanged(int index) {

    char buffer[80];

    sprintf(buffer, "%lf", ScopeList[index].PrimaryDia);
    ui->ScopePrimaryDiaLabel->setText(buffer);
    sprintf(buffer, "%lf", ScopeList[index].FocalRatio);
    ui->ScopeFocalRatioLabel->setText(buffer);
}
