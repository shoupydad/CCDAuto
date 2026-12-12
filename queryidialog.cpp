#include "queryidialog.h"
#include "ui_queryidialog.h"
#include <QMessageBox>
#include "mainwindow.h"

extern MainWindow *mainWindow;

QueryiDialog::QueryiDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::QueryiDialog)
{
    ui->setupUi(this);
}

QueryiDialog::~QueryiDialog()
{
    delete ui;
}

void QueryiDialog::on_OkayButton_clicked() {

    const char *buffer;

    buffer = qPrintable(ui->ValueTextEdit->toPlainText());
    sscanf(buffer, "%d", &newValue);
    whichButtonClicked = QMessageBox::Ok;
    hide();
}


void QueryiDialog::on_CancelButton_clicked() {

    whichButtonClicked = QMessageBox::Cancel;
    hide();
}


bool QueryiDialog::QueryI(const char *prefix, int *value, const char *suffix, int min, int max) {

    char buffer[160];

    whichButtonClicked = QMessageBox::NoButton;
    newValue = *value;
    sprintf(buffer, "%s (%d) %s (range: %d : %d):", prefix, *value, suffix, min, max);
    mainWindow->StatusPrint(buffer);
    ui->PromptLabel->setText(buffer);
    sprintf(buffer, "%d", *value);
    ui->ValueTextEdit->clear();
    ui->ValueTextEdit->appendPlainText(buffer);
    show();

    while (whichButtonClicked == QMessageBox::NoButton) {
        QApplication::processEvents();
    }

    if (whichButtonClicked == QMessageBox::Ok) {
        *value = newValue;
        return true;
    } else
        return false;
}
