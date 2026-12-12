#ifndef QUERYIDIALOG_H
#define QUERYIDIALOG_H

#include <QDialog>

namespace Ui {
class QueryiDialog;
}

class QueryiDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QueryiDialog(QWidget *parent = nullptr);
    ~QueryiDialog();

    void SetPromptText(const char *prompt);
    void SetValueLabelText(const char *text);
    void GetValueLabelText(const char *text);
    bool QueryI(const char *prefix, int *value, const char *suffix, int min, int max);

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::QueryiDialog *ui;
    int newValue;
    int whichButtonClicked;
};

#endif // QUERYIDIALOG_H
