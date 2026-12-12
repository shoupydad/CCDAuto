#ifndef PHOTOMETRYSETTINGSDIALOG_H
#define PHOTOMETRYSETTINGSDIALOG_H

#include <QDialog>

namespace Ui {
class PhotometrySettingsDialog;
}

class PhotometrySettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PhotometrySettingsDialog(QWidget *parent = nullptr);
    ~PhotometrySettingsDialog();

    void SetLogDirTextEdit(const char *text);
    bool isUseAstrometryCheckBoxChecked();
    void SetAperatureRadiusSpinBox(double value);
    void SetAperatureRadiusFWHMSpinBox(double value);
    void SetFWHMRadioButton(bool state);
    void SetZeroPointMagSpinBox(double value);
    void SetFindRadiusSpinBox(double value);
    void SetMinPeakSpinBox(int value);
    void SetMaxPeakSpinBox(int value);
    void SetMinFWHMSpinBox(double value);
    void SetMaxFWHMSpinBox(double value);
    void SetMinSeparationSpinBox(int value);
    void SetSkyInnerRadiusSpinBox(double value);
    void SetSkyOuterRadiusSpinBox(double value);
    void SetSkySigmaCut(double value);
    void SetLogFileBaseNameTextEdit(const char *text);
    void SetCCDAutoFormatCheckBox(bool state);
    void SetAAVSOFormatCheckBox(bool state);
    void SetPlotResultsCheckBox(bool state);
    void SetAutoFindCheckBox(bool state);
    void SetCalibrateCheckBox(bool state);
    void SetOffsetSkyCheckBox(bool state);
    void SetInteractiveCheckBox(bool state);
    void SetFailFindPercent(double percent);

    void   GetLogDirTextEdit(char *text, size_t line);
    double GetAperatureRadiusSpinBox();
    double GetAperatureRadiusFWHMSpinBox();
    bool   GetFWHMRadioButton();
    double GetZeroPointMagSpinBox();
    double GetFindRadiusSpinBox();
    int    GetMinPeakSpinBox();
    int    GetMaxPeakSpinBox();
    double GetMinFWHMSpinBox();
    double GetMaxFWHMSpinBox();
    int    GetMinSeparationSpinBox();
    double GetSkyInnerRadiusSpinBox();
    double GetSkyOuterRadiusSpinBox();
    double GetSkySigmaCut();
    void   GetLogFileBaseNameTextEdit(char *text, size_t len);
    bool   GetCCDAutoFormatCheckBox();
    bool   GetAAVSOFormatCheckBox();
    bool   GetPlotResultsCheckBox();
    bool   GetAutoFindCheckBox();
    bool   GetCalibrateCheckBox();
    bool   GetOffsetSkyCheckBox();
    bool   GetInteractiveCheckBox();
    double GetFailFindPercent();
    void   ShowTheDialog();

private slots:
    void on_SelectLogFolderButton_clicked();

    void on_StartBatchButton_clicked();

    void on_StopBatchButton_clicked();

    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

    void on_ShowPlotButton_clicked();

private:
    Ui::PhotometrySettingsDialog *ui;
};

#endif // PHOTOMETRYSETTINGSDIALOG_H
