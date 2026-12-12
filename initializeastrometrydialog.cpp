#include "initializeastrometrydialog.h"
#include "ui_initializeastrometrydialog.h"
#include "externs.h"
#include "doroutines.h"

InitializeAstrometryDialog::InitializeAstrometryDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::InitializeAstrometryDialog)
{
    ui->setupUi(this);
}

InitializeAstrometryDialog::~InitializeAstrometryDialog()
{
    delete ui;
}

void InitializeAstrometryDialog::on_OkayButton_clicked() {

    OkayButtonClicked = true;
    hide();
}

void InitializeAstrometryDialog::on_CancelButton_clicked() {

    hide();
}


void InitializeAstrometryDialog::SetRATextEdit(const char *text) {

    ui->RATextEdit->clear();
    ui->RATextEdit->appendPlainText(text);
}


void InitializeAstrometryDialog::SetDECTextEdit(const char *text) {

    ui->DECTextEdit->clear();
    ui->DECTextEdit->appendPlainText(text);
}


void InitializeAstrometryDialog::SetScaleTextEdit(const char *text) {

    ui->ScaleTextEdit->clear();
    ui->ScaleTextEdit->appendPlainText(text);
}


void InitializeAstrometryDialog::GetRATextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->RATextEdit->toPlainText()), len);
}


void InitializeAstrometryDialog::GetDECTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->DECTextEdit->toPlainText()), len);
}


void InitializeAstrometryDialog::GetScaleTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->ScaleTextEdit->toPlainText()), len);
}


bool InitializeAstrometryDialog::ShowTheDialog() {

    OkayButtonClicked = false;
    show();
    exec();
    return OkayButtonClicked;
}
