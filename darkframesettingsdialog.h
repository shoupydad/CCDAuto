#ifndef DARKFRAMESETTINGSDIALOG_H
#define DARKFRAMESETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class DarkFrameSettingsDialog;
}

class DarkFrameSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DarkFrameSettingsDialog(QWidget *parent = nullptr);
    ~DarkFrameSettingsDialog();

    void GetDarkFrameSettings(DARKFRAMESETTINGS *settings);
    void SetDarkFrameSettings(DARKFRAMESETTINGS *settings);
    void ShowTheDialog(CCD *ccd, DARKFRAMESETTINGS *settings);
    void HideTheDialog();

private slots:

    void on_DarkFrameSelectBiasFolderButton_clicked();

    void on_DarkFrameSelectDarkFolderButton_clicked();


    void on_OkayButton_clicked();

    void on_ExecuteButton_clicked();

    void on_CancelButton_clicked();

    void on_DarkFrame1x1RadioButton_clicked(bool checked);

    void on_DarkFrame2x2RadioButton_clicked(bool checked);

    void on_DarkFrame3x3RadioButton_clicked(bool checked);

private:
    Ui::DarkFrameSettingsDialog *ui;
    CCD *ccdPtr;
    DARKFRAMESETTINGS *settingsPtr;
};

#endif // DARKFRAMESETTINGSDIALOG_H
