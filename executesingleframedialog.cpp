#include "executesingleframedialog.h"
#include "ui_executesingleframedialog.h"

ExecuteSingleFrameDialog::ExecuteSingleFrameDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ExecuteSingleFrameDialog)
{
    ui->setupUi(this);
}

ExecuteSingleFrameDialog::~ExecuteSingleFrameDialog()
{
    delete ui;
}

void ExecuteSingleFrameDialog::on_ExecuteSingleFrameSelectDarkFolderButton_clicked()
{

}

void ExecuteSingleFrameDialog::on_ExecuteSingleFrameSelectImageFolderButton_clicked()
{

}

void ExecuteSingleFrameDialog::on_ExecuteSingleFrameOkayButton_clicked()
{

}

void ExecuteSingleFrameDialog::on_ExecuteSingleFrameExecuteButton_clicked()
{

}

void ExecuteSingleFrameDialog::on_ExecuteSingleFrameCancelButton_clicked()
{

}
