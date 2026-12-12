#include "yesnodialog.h"
#include "ui_yesnodialog.h"
#include <QAbstractButton>
#include "defines.h"
#include "doroutines.h"

YesNoDialog::YesNoDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::YesNoDialog)
{
    ui->setupUi(this);
}

YesNoDialog::~YesNoDialog()
{
    delete ui;
}


int YesNoDialog::ShowTheDialog(const char *TheQuestion) {

    ui->QuestionLabel->setText(TheQuestion);

    buttonClicked = NOANSWER;
    show();

    while (buttonClicked == NOANSWER)
        DoMainEvents();

    return buttonClicked;
}


void YesNoDialog::on_MainButtonBox_clicked(QAbstractButton *button)
{

    if ((QPushButton *)button == ui->MainButtonBox->button(QDialogButtonBox::Yes)) {
        buttonClicked = YES;
    } else if ((QPushButton *)button == ui->MainButtonBox->button(QDialogButtonBox::No)) {
        buttonClicked = NO;
    } else {
        buttonClicked = CANCEL;
    }

    hide();
}

