#ifndef SETIMAGEORIENTATOINDIALOG_H
#define SETIMAGEORIENTATOINDIALOG_H

#include <QDialog>

namespace Ui {
class SetImageOrientatoinDialog;
}

class SetImageOrientatoinDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SetImageOrientatoinDialog(QWidget *parent = nullptr);
    ~SetImageOrientatoinDialog();
    void ShowTheDialog();
    void SetRadioButtons(int NorthDir, int EastDir);
    void GetImagerOrientation(int *NorthDir, int *EastDir);

private slots:
    void on_buttonBox_accepted();

    void on_buttonBox_rejected();

private:
    Ui::SetImageOrientatoinDialog *ui;
    int NorthDir, EastDir;
};

#endif // SETIMAGEORIENTATOINDIALOG_H
