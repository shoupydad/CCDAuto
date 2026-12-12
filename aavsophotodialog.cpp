#include "aavsophotodialog.h"
#include "ui_aavsophotodialog.h"
#include "externs.h"
#include "mainwindow.h"

AAVSOPhotoDialog::AAVSOPhotoDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AAVSOPhotoDialog)
{
    ui->setupUi(this);
}

AAVSOPhotoDialog::~AAVSOPhotoDialog()
{
    delete ui;
}

void AAVSOPhotoDialog::on_OkayButton_clicked() {

    GetVarStarIDTextEdit(&photometrySettings.AAVSOVarStarID[0],
            sizeof(photometrySettings.AAVSOVarStarID));
    GetCompStarIDTextEdit(&photometrySettings.AAVSOCompStarID[0],
            sizeof(photometrySettings.AAVSOCompStarID));
    GetCheckStarIDTextEdit(&photometrySettings.AAVSOCheckStarID[0],
            sizeof(photometrySettings.AAVSOCheckStarID));
    GetChartDateTextEdit(&photometrySettings.AAVSOChartDate[0],
            sizeof(photometrySettings.AAVSOChartDate));
    OkayButtonClicked = true;
    hide();
}

void AAVSOPhotoDialog::on_CancelButton_clicked() {

    hide();
}


void AAVSOPhotoDialog::GetVarStarIDTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->VarStarIDTextEdit->toPlainText()), len);
}


void AAVSOPhotoDialog::GetCompStarIDTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->CompStarIDTextEdit->toPlainText()), len);
}


void AAVSOPhotoDialog::GetCheckStarIDTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->CheckStarIDTextEdit->toPlainText()), len);
}


void AAVSOPhotoDialog::GetChartDateTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ChartDateTextEdit->toPlainText()), len);
}


void AAVSOPhotoDialog::SetVarStarIDTextEdit(const char *text) {

    ui->VarStarIDTextEdit->clear();
    ui->VarStarIDTextEdit->appendPlainText(text);
}


void AAVSOPhotoDialog::SetCompStarIDTextEdit(const char *text) {

    ui->CompStarIDTextEdit->clear();
    ui->CompStarIDTextEdit->appendPlainText(text);
}


void AAVSOPhotoDialog::SetCheckStarIDTextEdit(const char *text) {

    ui->CheckStarIDTextEdit->clear();
    ui->CheckStarIDTextEdit->appendPlainText(text);
}


void AAVSOPhotoDialog::SetChartDateTextEdit(const char *text) {

    ui->ChartDateTextEdit->clear();
    ui->ChartDateTextEdit->appendPlainText(text);
}


bool AAVSOPhotoDialog::ShowTheDialog() {

    OkayButtonClicked = false;
    exec();
    return OkayButtonClicked;
}


void AAVSOPhotoDialog::HideTheDialog() {

    hide();
}

