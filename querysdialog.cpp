#include "querysdialog.h"
#include "ui_querysdialog.h"
#include <QMessageBox>

QuerySDialog::QuerySDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::QuerySDialog)
{
    ui->setupUi(this);
}

QuerySDialog::~QuerySDialog()
{
    delete ui;
}

bool QuerySDialog::ExecTheDialog(const char *prompt, char *string, size_t len) {

    ui->PromptLabel->setText(prompt);
    ui->StringTextEdit->setText(string);
    whichButtonClicked = QMessageBox::NoButton;

    show();

    while (whichButtonClicked == QMessageBox::NoButton) {
        QApplication::processEvents();
    }

    if (whichButtonClicked == QMessageBox::Ok) {
        strncpy(string, qPrintable(ui->StringTextEdit->toPlainText()), len);
        return true;
    } else
        return false;
}

void QuerySDialog::on_OkayButton_clicked() {

    whichButtonClicked = QMessageBox::Ok;
//    hide();
}


void QuerySDialog::on_CancelButton_clicked() {

    whichButtonClicked = QMessageBox::Cancel;
//    hide();
}

