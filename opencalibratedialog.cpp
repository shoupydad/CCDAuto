#include "opencalibratedialog.h"
#include "ui_opencalibratedialog.h"
#include <QFileDialog>
#include "externs.h"
#include "mainwindow.h"
#include "doroutines.h"

OpenCalibrateDialog::OpenCalibrateDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::OpenCalibrateDialog)
{
    ui->setupUi(this);
}


OpenCalibrateDialog::~OpenCalibrateDialog() {
    delete ui;
}


void OpenCalibrateDialog::on_OkayButton_clicked() {

    GetSettings(settingsSavePtr);
    hide();
    OkayClicked = true;
}


void OpenCalibrateDialog::on_CancelButton_clicked() {

    hide();
    CancelClicked = true;
}


bool OpenCalibrateDialog::ShowTheDialog(SINGLESETTINGS *settings) {

    settingsSavePtr = settings;
    SetSettings(settings);
    setModal(true);
    OkayClicked = CancelClicked = false;
    show();
    while ((! OkayClicked) && (! CancelClicked)) {
        DoMainEvents();
    }
    return OkayClicked;
}


void OpenCalibrateDialog::HideTheDialog() {

    hide();
}


void OpenCalibrateDialog::SetSettings(SINGLESETTINGS *settings) {

    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(settings->BiasDir);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(settings->DarkDir);
    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(settings->FlatDir);

    ui->BiasOptionsComboBox->setCurrentIndex(settings->biasOption);
    ui->DarkOptionsComboBox->setCurrentIndex(settings->darkOption);
    ui->FlatOptionsComboBox->setCurrentIndex(settings->flatOption);

}


void OpenCalibrateDialog::GetSettings(SINGLESETTINGS *settings) {

    strncpy(settings->BiasDir, qPrintable(ui->BiasDirTextEdit->toPlainText()), sizeof(settings->BiasDir));
    strncpy(settings->DarkDir, qPrintable(ui->DarkDirTextEdit->toPlainText()), sizeof(settings->DarkDir));
    strncpy(settings->FlatDir, qPrintable(ui->FlatDirTextEdit->toPlainText()), sizeof(settings->FlatDir));

    settings->biasOption = ui->BiasOptionsComboBox->currentIndex();
    settings->darkOption = ui->DarkOptionsComboBox->currentIndex();
    settings->flatOption = ui->FlatOptionsComboBox->currentIndex();
}


void OpenCalibrateDialog::on_SelectBiasFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Bias Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->BiasDirTextEdit->clear();
    ui->BiasDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void OpenCalibrateDialog::on_SelectDarkFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Dark Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DarkDirTextEdit->clear();
    ui->DarkDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


void OpenCalibrateDialog::on_SelectFlatFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Flat Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->FlatDirTextEdit->clear();
    ui->FlatDirTextEdit->appendPlainText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}


