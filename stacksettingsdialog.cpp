#include "stacksettingsdialog.h"
#include "ui_stacksettingsdialog.h"

StackSettingsDialog::StackSettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::StackSettingsDialog)
{
    ui->setupUi(this);
}

StackSettingsDialog::~StackSettingsDialog()
{
    delete ui;
}
