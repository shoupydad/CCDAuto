#include "queryrdialog.h"
#include "ui_queryrdialog.h"
#include <QMessageBox>

QueryRDialog::QueryRDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::QueryRDialog)
{
    ui->setupUi(this);
}

QueryRDialog::~QueryRDialog()
{
    delete ui;
}

void QueryRDialog::on_OkayButton_clicked() {

    const char *buffer;

    buffer = qPrintable(ui->ValueTextEdit->toPlainText());
    sscanf(buffer, "%lf", &newValue);
    whichButtonClicked = QMessageBox::Ok;
    hide();
}

void QueryRDialog::on_CancelButton_clicked() {

    whichButtonClicked = QMessageBox::Cancel;
    hide();
}

bool QueryRDialog::QueryR(const char *prefix, double *value, const char *suffix, double min, double max) {

    char buffer[160];

    whichButtonClicked = QMessageBox::NoButton;
    newValue = *value;
    sprintf(buffer, "%s (%5.1lf) %s (range: %5.1lf : %5.1lf):", prefix, *value, suffix, min, max);
    ui->PromptLabel->setText(buffer);
    sprintf(buffer, "%5.1lf", *value);
    ui->ValueTextEdit->clear();
    ui->ValueTextEdit->appendPlainText(buffer);
    show();

    while (whichButtonClicked == QMessageBox::NoButton) {
        QApplication::processEvents();
    }

    if ((whichButtonClicked == QMessageBox::Ok) && (newValue >= min) && (newValue <= max)) {
        *value = newValue;
        return true;
    } else
        return false;
}
