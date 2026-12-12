#include "standardfieldparmsdialog.h"
#include "ui_standardfieldparmsdialog.h"
#include "doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

StandardFieldParmsDialog::StandardFieldParmsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::StandardFieldParmsDialog)
{
    ui->setupUi(this);
}

StandardFieldParmsDialog::~StandardFieldParmsDialog()
{
    delete ui;
}

bool StandardFieldParmsDialog::ShowTheDialog(STANDARDFIELD *fieldPtr) {

    int hours, mins, degs, nItems;
    double secs, raHours, decDegs;
    char buffer[80], Message[500];

    // Set dialog values from current field

    ui->NameLineEdit->setText(QString(fieldPtr->name));
    ConvertRAtoHMS(fieldPtr->ra, &hours, &mins, &secs);
    sprintf(buffer, "%02d:%02d:%04.1lf", hours, mins, secs);
    ui->RALineEdit->setText(QString(buffer));
    ConvertDECtoDMS(fieldPtr->dec, &degs, &mins, &secs);
    sprintf(buffer, "%03d:%02d:%04.1lf", degs, mins, secs);
    ui->DECLineEdit->setText(QString(buffer));
    ui->FOVSpinBox->setValue(fieldPtr->FOV);
    ui->MagLimitSpinBox->setValue(fieldPtr->magLimit);

    // Show dialog and wait for user to click okay or cancel

    Accepted = Rejected = false;
    do {
        show();
        while ((! Accepted) && (! Rejected)) {
            DoMainEvents();
        }

        // If okay clicked, get new values

        if (Accepted) {
            strncpy(buffer, qPrintable(ui->RALineEdit->text()), sizeof(buffer));
            nItems = sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
            if (nItems != 3) {
                Accepted = false;
                sprintf(Message, "*** Warning - bad format in RA: %s", buffer);
                mainWindow->StatusPrint(Message);
                continue;
            } else {
                ConvertHMStoRA(hours, mins, secs, &raHours);
                if ((raHours < 0.0) || (raHours >= 24.0)) {
                    Accepted = false;
                    sprintf(Message, "*** Warning - bad format in RA: %s", buffer);
                    mainWindow->StatusPrint(Message);
                    continue;
                }
            }
            strncpy(buffer, qPrintable(ui->DECLineEdit->text()), sizeof(buffer));
            nItems = sscanf(buffer, "%d:%d:%lf", &degs, &mins, &secs);
            if (nItems != 3) {
                Accepted = false;
                sprintf(Message, "*** Warning - bad format in DEC: %s", buffer);
                mainWindow->StatusPrint(Message);
                continue;
            } else {
                ConvertDMStoDEC(degs, mins, secs, &decDegs);
                if ((decDegs < -90.0) || (decDegs > 90.0)) {
                    Accepted = false;
                    sprintf(Message, "*** Warning - bad format in DEC: %s", buffer);
                    mainWindow->StatusPrint(Message);
                    continue;
                }
            }
            strncpy(fieldPtr->name, qPrintable(ui->NameLineEdit->text()), sizeof(fieldPtr->name));
            fieldPtr->FOV = ui->FOVSpinBox->value();
            fieldPtr->magLimit = ui->MagLimitSpinBox->value();
        }
    } while ((! Accepted) && (! Rejected));

    hide();

    return Accepted;
}

void StandardFieldParmsDialog::on_buttonBox_accepted() {

    Accepted= true;
}


void StandardFieldParmsDialog::on_buttonBox_rejected() {

    Rejected = true;
}

