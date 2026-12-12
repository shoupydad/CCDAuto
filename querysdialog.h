#ifndef QUERYSDIALOG_H
#define QUERYSDIALOG_H

#include <QDialog>

namespace Ui {
class QuerySDialog;
}

class QuerySDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QuerySDialog(QWidget *parent = nullptr);
    ~QuerySDialog();
    bool ExecTheDialog(const char *prompt, char *string, size_t len);

private slots:

    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::QuerySDialog *ui;
    int whichButtonClicked;
};

#endif // QUERYSDIALOG_H
