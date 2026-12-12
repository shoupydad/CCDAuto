#ifndef CORRECTIMAGEFILESDIALOG_H
#define CORRECTIMAGEFILESDIALOG_H

#include <QDialog>

namespace Ui {
class CorrectImageFilesDialog;
}

class CorrectImageFilesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CorrectImageFilesDialog(QWidget *parent = nullptr);
    ~CorrectImageFilesDialog();

    void ShowTheDialog();

private slots:
    void on_CloseButton_clicked();

    void on_StartButton_clicked();

    void on_SelectDirButton_clicked();

private:
    Ui::CorrectImageFilesDialog *ui;
};

#endif // CORRECTIMAGEFILESDIALOG_H
