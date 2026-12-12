#ifndef EDITACOUTLETNAMESDIALOG_H
#define EDITACOUTLETNAMESDIALOG_H

#include <QDialog>

namespace Ui {
class EditACOutletNamesDialog;
}

class EditACOutletNamesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EditACOutletNamesDialog(QWidget *parent = nullptr);
    ~EditACOutletNamesDialog();

    void ShowTheDialog();


private slots:
    void on_MainButtonBox_accepted();

    void on_MainButtonBox_rejected();

private:
    Ui::EditACOutletNamesDialog *ui;
};

#endif // EDITACOUTLETNAMESDIALOG_H
