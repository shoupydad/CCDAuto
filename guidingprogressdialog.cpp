#include "guidingprogressdialog.h"
#include "ui_guidingprogressdialog.h"

GuidingProgressDialog::GuidingProgressDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::GuidingProgressDialog)
{
    ui->setupUi(this);
}

GuidingProgressDialog::~GuidingProgressDialog()
{
    delete ui;
}



void GuidingProgressDialog::SetProgressLabelText(const char *text) {

    ui->ProgressLabel->setText(text);
}

void GuidingProgressDialog::SetProgressBarValue(int percent) {

    ui->progressBar->setValue(percent);
}


void GuidingProgressDialog::ShowTheDialog() {

    this->show();
}


void GuidingProgressDialog::HideTheDialog() {

    this->hide();
}
