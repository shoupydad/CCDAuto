#include "editacoutletnamesdialog.h"
#include "ui_editacoutletnamesdialog.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

EditACOutletNamesDialog::EditACOutletNamesDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::EditACOutletNamesDialog)
{
    ui->setupUi(this);
}


EditACOutletNamesDialog::~EditACOutletNamesDialog()
{
    delete ui;
}


void EditACOutletNamesDialog::on_MainButtonBox_accepted() {

    mainWindow->SetACOutletName(1, qPrintable(ui->ACOutletName1LineEdit->text()));
    mainWindow->SetACOutletName(2, qPrintable(ui->ACOutletName2LineEdit->text()));
    mainWindow->SetACOutletName(3, qPrintable(ui->ACOutletName3LineEdit->text()));
    mainWindow->SetACOutletName(4, qPrintable(ui->ACOutletName4LineEdit->text()));
    mainWindow->SetACOutletName(5, qPrintable(ui->ACOutletName5LineEdit->text()));
    mainWindow->SetACOutletName(6, qPrintable(ui->ACOutletName6LineEdit->text()));
}


void EditACOutletNamesDialog::on_MainButtonBox_rejected() {

    this->hide();
}


void EditACOutletNamesDialog::ShowTheDialog() {

    ui->ACOutletName1LineEdit->setText(mainWindow->GetACOutletName(1));
    ui->ACOutletName2LineEdit->setText(mainWindow->GetACOutletName(2));
    ui->ACOutletName3LineEdit->setText(mainWindow->GetACOutletName(3));
    ui->ACOutletName4LineEdit->setText(mainWindow->GetACOutletName(4));
    ui->ACOutletName5LineEdit->setText(mainWindow->GetACOutletName(5));
    ui->ACOutletName6LineEdit->setText(mainWindow->GetACOutletName(6));

    show();
}
