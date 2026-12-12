#include "setimageorientatoindialog.h"
#include "ui_setimageorientatoindialog.h"
#include "types.h"
#include "externs.h"

SetImageOrientatoinDialog::SetImageOrientatoinDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SetImageOrientatoinDialog)
{
    ui->setupUi(this);
    NorthDir = ORIENTATION_LEFT;
    EastDir = ORIENTATION_DOWN;
}

SetImageOrientatoinDialog::~SetImageOrientatoinDialog()
{
    delete ui;
}

void SetImageOrientatoinDialog::ShowTheDialog() {

    // Save current values in case cancel button is hit

    if (ui->NorthUpRadioButton->isChecked())
        NorthDir = ORIENTATION_UP;
    else if (ui->NorthRightRadioButton->isChecked())
        NorthDir = ORIENTATION_RIGHT;
    else if (ui->NorthDownRadioButton->isChecked())
        NorthDir = ORIENTATION_DOWN;
    else if (ui->NorthLeftRadioButton->isChecked())
        NorthDir = ORIENTATION_LEFT;

    if (ui->EastUpRadioButton->isChecked())
        EastDir = ORIENTATION_UP;
    else if (ui->EastRightRadioButton->isChecked())
        EastDir = ORIENTATION_RIGHT;
    else if (ui->EastDownRadioButton->isChecked())
        EastDir = ORIENTATION_DOWN;
    else if (ui->EastLeftRadioButton->isChecked())
        EastDir = ORIENTATION_LEFT;

    show();
}

void SetImageOrientatoinDialog::on_buttonBox_accepted() {

    // Set Image orientation in current image

    GetImagerOrientation(&ccd->Image.NorthDir, &ccd->Image.EastDir);
    hide();
}


void SetImageOrientatoinDialog::on_buttonBox_rejected() {

    // Dialog rejected, so reset status to previous

    SetRadioButtons(NorthDir, EastDir);
    hide();
}

void SetImageOrientatoinDialog::GetImagerOrientation(int *NorthDir, int *EastDir) {

    if (ui->NorthUpRadioButton->isChecked())
        *NorthDir = ORIENTATION_UP;
    else if (ui->NorthRightRadioButton->isChecked())
        *NorthDir = ORIENTATION_RIGHT;
    else if (ui->NorthDownRadioButton->isChecked())
        *NorthDir = ORIENTATION_DOWN;
    else if (ui->NorthLeftRadioButton->isChecked())
        *NorthDir = ORIENTATION_LEFT;

    if (ui->EastUpRadioButton->isChecked())
        *EastDir = ORIENTATION_UP;
    else if (ui->EastRightRadioButton->isChecked())
        *EastDir = ORIENTATION_RIGHT;
    else if (ui->EastDownRadioButton->isChecked())
        *EastDir = ORIENTATION_DOWN;
    else if (ui->EastLeftRadioButton->isChecked())
        *EastDir = ORIENTATION_LEFT;

}

void SetImageOrientatoinDialog::SetRadioButtons(int NorthDir, int EastDir) {

    switch (NorthDir) {
        case ORIENTATION_UP: // North up
            ui->NorthUpRadioButton->setChecked(true);
            break;
        case ORIENTATION_RIGHT: // North right
            ui->NorthRightRadioButton->setChecked(true);
            break;
        case ORIENTATION_DOWN: // North down
            ui->NorthDownRadioButton->setChecked(true);
            break;
        case ORIENTATION_LEFT: // North left
            ui->NorthLeftRadioButton->setChecked(true);
            break;
    }

    switch (EastDir) {
        case ORIENTATION_UP: // East up
            ui->EastUpRadioButton->setChecked(true);
            break;
        case ORIENTATION_RIGHT: // East right
            ui->EastRightRadioButton->setChecked(true);
            break;
        case ORIENTATION_DOWN: // East down
            ui->EastDownRadioButton->setChecked(true);
            break;
        case ORIENTATION_LEFT: // East left
            ui->EastLeftRadioButton->setChecked(true);
            break;
    }
}
