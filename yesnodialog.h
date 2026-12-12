#ifndef YESNODIALOG_H
#define YESNODIALOG_H

#include <QDialog>
#include <QAbstractButton>

namespace Ui {
class YesNoDialog;
}

class YesNoDialog : public QDialog
{
    Q_OBJECT

public:
    explicit YesNoDialog(QWidget *parent = nullptr);
    ~YesNoDialog();
    int ShowTheDialog(const char *TheQuestion);

private slots:

    void on_MainButtonBox_clicked(QAbstractButton *button);

private:
    Ui::YesNoDialog *ui;
    int buttonClicked;
};

#endif // YESNODIALOG_H
