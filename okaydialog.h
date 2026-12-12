#ifndef OKAYDIALOG_H
#define OKAYDIALOG_H

#include <QDialog>

namespace Ui {
class OkayDialog;
}

class OkayDialog : public QDialog
{
    Q_OBJECT

public:
    explicit OkayDialog(QWidget *parent = nullptr);
    ~OkayDialog();

    int ShowTheDialog(const char *text);

private slots:
    void on_MainButtonBox_accepted();

    void on_MainButtonBox_rejected();

private:
    Ui::OkayDialog *ui;

    int buttonClicked;
};

#endif // OKAYDIALOG_H
