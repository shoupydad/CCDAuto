#include "calibrateinstrumentselectordialog.h"
#include "ui_calibrateinstrumentselectordialog.h"

#include "externs.h"
#include "doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;


CalibrateInstrumentSelectorDialog::CalibrateInstrumentSelectorDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CalibrateInstrumentSelectorDialog)
{
    ui->setupUi(this);
}

CalibrateInstrumentSelectorDialog::~CalibrateInstrumentSelectorDialog()
{
    delete ui;
}


void CalibrateInstrumentSelectorDialog::ShowTheDialog() {

    show();
}


void CalibrateInstrumentSelectorDialog::on_buttonBox_accepted() {

    hide();
}


void CalibrateInstrumentSelectorDialog::on_buttonBox_rejected() {

    hide();
}

void CalibrateInstrumentSelectorDialog::SetParms() {

    char *cPtr;

    ui->PortNumberSpinBox->setValue(1);
    cPtr = mainWindow->GetISPortName(1);
    if (cPtr != nullptr) {
        ui->PortNameLineEdit->setText(cPtr);
    }


}


void CalibrateInstrumentSelectorDialog::on_StepButton_clicked() {

}


void CalibrateInstrumentSelectorDialog::on_SetButton_clicked() {

}

