#include "progressdialog.h"
#include "ui_progressdialog.h"

ProgressDialog::ProgressDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ProgressDialog)
{
    ui->setupUi(this);
}

ProgressDialog::~ProgressDialog()
{
    delete ui;
}

void ProgressDialog::on_CancelButton_clicked() {

    this->CancelRequested = true;    
}


void ProgressDialog::SetProgressLabelText(const char *text) {

    ui->ProgressDialogLabel->setText(text);
}

void ProgressDialog::SetProgressBarValue(int percent) {

    ui->progressBar->setValue(percent);
}


void ProgressDialog::ShowTheDialog() {

    this->CancelRequested = false;
    this->show();
}


void ProgressDialog::HideTheDialog() {

    this->hide();
}
