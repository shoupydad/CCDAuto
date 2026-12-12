#ifndef CALIBRATEIMAGESDIALOG_H
#define CALIBRATEIMAGESDIALOG_H

#include <QDialog>

namespace Ui {
class CalibrateImagesDialog;
}

class CalibrateImagesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CalibrateImagesDialog(QWidget *parent = nullptr);
    ~CalibrateImagesDialog();

    void ShowTheDialog();

private slots:

    void on_SetCalsButton_clicked();

    void on_StartButton_clicked();

    void on_SelectDirButton_clicked();

    void on_CloseButton_clicked();

    void on_AbortButton_clicked();

    void on_SelectRawDirButton_clicked();

    void on_SelectCalDirButton_clicked();

private:
    Ui::CalibrateImagesDialog *ui;

    bool AbortButtonClicked;
};

#endif // CALIBRATEIMAGESDIALOG_H
