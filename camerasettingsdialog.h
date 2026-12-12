#ifndef CAMERASETTINGSDIALOG_H
#define CAMERASETTINGSDIALOG_H

#include <QDialog>

namespace Ui {
class CameraSettingsDialog;
}

class CameraSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CameraSettingsDialog(QWidget *parent = nullptr);
    ~CameraSettingsDialog();
    void ShowTheDialog();
    void HideTheDialog();

private slots:
    void on_CameraSettingsDialogOkayButton_clicked();

    void on_CameraSettingsDialogCancelButton_clicked();

private:
    Ui::CameraSettingsDialog *ui;
};

#endif // CAMERASETTINGSDIALOG_H
