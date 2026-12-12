#include "slewscopedialog.h"
#include "ui_slewscopedialog.h"
#include"doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

SlewScopeDialog::SlewScopeDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SlewScopeDialog)
{
    ui->setupUi(this);
}

SlewScopeDialog::~SlewScopeDialog()
{
    delete ui;
}

void SlewScopeDialog::ShowTheDialog(OBJECT *objPtr) {

    ui->ObjectNameTextEdit->clear();
    if (strlen(objPtr->name) > 0) {
        ui->ObjectNameTextEdit->appendPlainText(objPtr->name);
        ui->ObjectRALabel->setText(objPtr->ra);
        ui->ObjectDECLabel->setText(objPtr->dec);
     } else {
        ui->ObjectNameTextEdit->appendPlainText("none");
        ui->ObjectDECLabel->setText("N/A");
        ui->ObjectRALabel->setText("N/A");
    }

    show();
}

void SlewScopeDialog::on_CloseButton_clicked() {

    hide();
}


void SlewScopeDialog::on_RADECSlewButton_clicked() {

    int hours, degs, mins, nItems;
    double secs, RA, DEC;
    char buffer[80], Message[300];

    // Get RA & DEC from dialog text boxes

    strncpy(buffer, qPrintable(ui->RATextEdit->toPlainText()), sizeof(buffer)-1);
    nItems = sscanf(buffer, "%2d:%2d:%lf", &hours, &mins, &secs);
    if (nItems != 3) {
        sprintf(Message, "*** Warning - Bad format in RA: %s (on_RADECSlewButton_clicked)", buffer);
        mainWindow->StatusPrint(Message);
        return;
    }
    ConvertHMStoRA(hours, mins, secs, &RA);

    strncpy(buffer, qPrintable(ui->DECTextEdit->toPlainText()), sizeof(buffer));
    nItems = sscanf(buffer, "%2d:%2d:%lf", &degs, &mins, &secs);
    if (nItems != 3) {
        sprintf(Message, "*** Warning - Bad format in DEC: %s (on_RADECSlewButton_clicked)", buffer);
        mainWindow->StatusPrint(Message);
        return;
    }
    ConvertDMStoDEC(degs, mins, secs, &DEC);

    // Check valid values of RA & DEC

    if ((RA < 0.0) || (RA >= 24.0)) {
        sprintf(Message, "*** Warning - Bad value of RA: %lf (on_RADECSlewButton_clicked)", RA);
        mainWindow->StatusPrint(Message);
        return;
    }

    if ((DEC < -90.0) || (DEC >= 90.0)) {
        sprintf(Message, "*** Warning - Bad value of DEC: %lf (on_RADECSlewButton_clicked)", DEC);
        mainWindow->StatusPrint(Message);
        return;
    }

    // Slew the scope

    if (! mainWindow->mount.SlewTo(RA, DEC)) {
        sprintf(Message, "*** Warning - Error while slewing to position: %lf, %lf (on_ObjectSlewButton_clicked)", RA, DEC);
        mainWindow->StatusPrint(Message);
    }



}


void SlewScopeDialog::on_AzAltSlewButton_clicked() {

}


void SlewScopeDialog::on_ObjectSlewButton_clicked() {

    double RA, DEC, secs;
    int hours, mins, degs;
    char name[80], Message[200];
    OBJECT object;

    // Find object in object list

    strncpy(name, qPrintable(ui->ObjectNameTextEdit->toPlainText()), sizeof(name));
    if (! GetObjectInfo(name, &object)) {
        sprintf(Message, "*** Warning - Can't find object %s, in the list (on_ObjectSlewButton_clicked)", name);
        mainWindow->StatusPrint(Message);
        return;
    }

    // Get RA & DEC of object

    sscanf(object.ra, "%d:%d:%lf", &hours, &mins, &secs);
    ConvertHMStoRA(hours, mins, secs, &RA);
    if ((RA < 0.0) || (RA >= 24.0)) {
        sprintf(Message, "*** Warning - Bad object RA: %s (on_ObjectSlewButton_clicked)", object.ra);
        mainWindow->StatusPrint(Message);
        return;
    }
    sscanf(object.dec, "%d:%d:%lf", &degs, &mins, &secs);
    ConvertHMStoRA(degs, mins, secs, &DEC);
    if ((DEC < -90.0) || (DEC > 90.0)) {
        sprintf(Message, "*** Warning - Bad object DEC: %s (on_ObjectSlewButton_clicked)", object.dec);
        mainWindow->StatusPrint(Message);
        return;
    }

    // Slew the scope

    if (! mainWindow->mount.SlewTo(RA, DEC)) {
        sprintf(Message, "*** Warning - Error while slewing to object %s (on_ObjectSlewButton_clicked)", object.name);
        mainWindow->StatusPrint(Message);
    }

    return;
}

