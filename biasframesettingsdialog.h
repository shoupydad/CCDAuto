#ifndef BIASFRAMESETTINGSDIALOG_H
#define BIASFRAMESETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class BiasFrameSettingsDialog;
}

class BiasFrameSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BiasFrameSettingsDialog(QWidget *parent = nullptr);
    ~BiasFrameSettingsDialog();

    void SetBiasSettings(BIASFRAMESETTINGS *settings);
    void GetBiasSettings(BIASFRAMESETTINGS *settings);
    void ShowTheDialog(CCD *ccd, BIASFRAMESETTINGS *settings);
    void HideTheDialog();
/*
    void SetExposureSpinBox(double exposure);
    void GetExposureSpinBox(double *exposure);
    void SetNumFramesSpinBox(int numFrames);
    void GetNumFramesSpinBox(int *numFrames);
    void SetFrameSize(int x, int y, int w, int h);
    void GetFrameSize(int *x, int *y, int *w, int *h);
    void SetBiasFolderText(const char *text);
    void GetBiasFolderText( char *text);
*/
private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

    void on_ExecuteButton_clicked();

    void on_SelectFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked(bool checked);

    void on_Binning2x2RadioButton_clicked(bool checked);

    void on_Binning3x3RadioButton_clicked(bool checked);

private:
    Ui::BiasFrameSettingsDialog *ui;
    BIASFRAMESETTINGS *settingsPtr;
    CCD *ccdPtr;
};

#endif // BIASFRAMESETTINGSDIALOG_H
