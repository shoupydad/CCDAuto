#ifndef QUERYRDIALOG_H
#define QUERYRDIALOG_H

#include <QDialog>

namespace Ui {
class QueryRDialog;
}

class QueryRDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QueryRDialog(QWidget *parent = nullptr);
    ~QueryRDialog();

    void SetPromptText(const char *prompt);
    void SetValueLabelText(const char *text);
    void GetValueLabelText(const char *text);
    bool QueryR(const char *prefix, double *value, const char *suffix, double min, double max);

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

private:
    Ui::QueryRDialog *ui;
    double newValue;
    int whichButtonClicked;
};

#endif // QUERYRDIALOG_H
