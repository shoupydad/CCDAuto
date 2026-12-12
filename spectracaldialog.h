#ifndef SPECTRACALDIALOG_H
#define SPECTRACALDIALOG_H

#include <QDialog>

#include "types.h"

namespace Ui {
class SpectraCalDialog;
}

class SpectraCalDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SpectraCalDialog(QWidget *parent = nullptr);
    ~SpectraCalDialog();

    void ShowTheDialog(SPECTRACALFRAMESETTINGS *settings);
    void HideTheDialog();
    void SetSettings(SPECTRACALFRAMESETTINGS *settings);
    void GetSettings(SPECTRACALFRAMESETTINGS *settings);

private slots:
    void on_OkayButton_clicked();

    void on_ExecuteButton_clicked();

    void on_CancelButton_clicked();

    void on_SelectBiasFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_SelectCalFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked();

    void on_Binning2x2RadioButton_clicked();

    void on_Binning3x3RadioButton_clicked();

private:
    Ui::SpectraCalDialog *ui;
    CCD *ccdPtr;

    SPECTRACALFRAMESETTINGS *calFrameSettingsSavePtr;
};

#endif // SPECTRACALDIALOG_H
