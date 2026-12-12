#include "pickalignstardialog.h"
#include "ui_pickalignstardialog.h"

PickAlignStarDialog::PickAlignStarDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PickAlignStarDialog)
{
    ui->setupUi(this);
}

PickAlignStarDialog::~PickAlignStarDialog()
{
    delete ui;
}

void PickAlignStarDialog::on_OkayButton_clicked()
{

}

void PickAlignStarDialog::on_ApplyButton_clicked()
{

}

void PickAlignStarDialog::on_CancelButton_clicked()
{

}

void PickAlignStarDialog::SetBoxX1Text(const char *text) {

    ui->BoxX1Label->setText(text);
}


void PickAlignStarDialog::SetBoxY1Text(const char *text) {

    ui->BoxY1Label->setText(text);
}


void PickAlignStarDialog::SetBoxX2Text(const char *text) {

    ui->BoxX2Label->setText(text);
}


void PickAlignStarDialog::SetBoxY2Text(const char *text) {

    ui->BoxY2Label->setText(text);
}


void PickAlignStarDialog::SetStarXText(const char *text) {

    ui->StarXLabel->setText(text);
}


void PickAlignStarDialog::SetStarYText(const char *text) {

    ui->StarYLabel->setText(text);
}


void PickAlignStarDialog::SetStarMaxText(const char *text) {

    ui->StarMaxLabel->setText(text);
}


void PickAlignStarDialog::ShowThisDialog() {

    show();
}


void PickAlignStarDialog::HideThisDialog() {

    hide();
}


void PickAlignStarDialog::GetStarXText(char *text, size_t len) {

    const char *buffer;

    buffer = qPrintable(ui->StarXLabel->text());
    strncpy(text, buffer, len);
}


void PickAlignStarDialog::GetStarYText(char *text, size_t len) {

    const char *buffer;

    buffer = qPrintable(ui->StarYLabel->text());
    strncpy(text, buffer, len);
}
