#include "editinstrumentselectorportsdialog.h"
#include "ui_editinstrumentselectorportsdialog.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;


EditInstrumentSelectorPortsDialog::EditInstrumentSelectorPortsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::EditInstrumentSelectorPortsDialog)
{
    ui->setupUi(this);
}


EditInstrumentSelectorPortsDialog::~EditInstrumentSelectorPortsDialog() {
    delete ui;
}


void EditInstrumentSelectorPortsDialog::ShowTheDialog() {

    ui->Port1NameLineEdit->setText(mainWindow->GetISPortName(1));
    ui->Port2NameLineEdit->setText(mainWindow->GetISPortName(2));
    ui->Port3NameLineEdit->setText(mainWindow->GetISPortName(3));
    ui->Port4NameLineEdit->setText(mainWindow->GetISPortName(4));

    show();

}

void EditInstrumentSelectorPortsDialog::on_MainButtonBox_accepted() {

    mainWindow->SetISPortName(1, qPrintable(ui->Port1NameLineEdit->text()));
    mainWindow->SetISPortName(2, qPrintable(ui->Port2NameLineEdit->text()));
    mainWindow->SetISPortName(3, qPrintable(ui->Port3NameLineEdit->text()));
    mainWindow->SetISPortName(4, qPrintable(ui->Port4NameLineEdit->text()));

}

void EditInstrumentSelectorPortsDialog::on_MainButtonBox_rejected() {

    hide();
}
