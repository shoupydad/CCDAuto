#include "okaydialog.h"
#include "ui_okaydialog.h"
#include "defines.h"
#include "doroutines.h"

OkayDialog::OkayDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::OkayDialog)
{
    ui->setupUi(this);
}

OkayDialog::~OkayDialog()
{
    delete ui;
}


int OkayDialog::ShowTheDialog(const char *text) {

    ui->QuestionLabel->setText(text);

    buttonClicked = NOANSWER;
    show();

    while (buttonClicked == NOANSWER) {
        DoMainEvents();
    }

    hide();
    return buttonClicked;
}

void OkayDialog::on_MainButtonBox_accepted() {

    buttonClicked = OKAY;
}


void OkayDialog::on_MainButtonBox_rejected() {

    buttonClicked = CANCEL;
}

