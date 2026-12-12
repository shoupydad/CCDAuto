#ifndef SINGLESETTINGSDIALOG_H
#define SINGLESETTINGSDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class SingleSettingsDialog;
}

class SingleSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SingleSettingsDialog(QWidget *parent = nullptr);
    ~SingleSettingsDialog();
    void SetImagingCCDRadioButton(bool state);
    bool GetImagingCCDRadioButton();
    void SetWhichBinningRadioButton(int binning);
    int  GetWhichBinningRadioButton();
    void SetBiasOptionComboBox(int option);
    int  GetBiasOptionComboBox();
    void SetBiasDirTextEdit(const char *text);
    void GetBiasDirTextEdit(char *text, size_t len);
    void SetDarkOptionComboBox(int option);
    int  GetDarkOptionComboBox();
    void SetDarkMethod(DARK_FRAME_METHODS method);
    DARK_FRAME_METHODS GetDarkMethod();
    void SetDarkDirTextEdit(const char *text);
    void GetDarkDirTextEdit(char *text, size_t len);
    void SetFlatOptionComboBox(int option);
    int  GetFlatOptionComboBox();
    void SetFlatDirTextEdit(const char *text);
    void GetFlatDirTextEdit(char *text, size_t len);
    void SetExposureSpinBox(double exposure);
    double GetExposureSpinBox();
    void SetFrameTextEdit(const char *text);
    void GetFrameTextEdit(char *text, size_t len);
    void SetObjectNameTextEdit(const char *text);
    void GetObjectNameTextEdit(char *text, size_t len);
    void SetImageDirTextEdit(const char *text);
    void GetImageDirTextEdit(char *text, size_t len);
    void SetSingleSettings();
    void GetSingleSettings();
    void ShowTheDialog();
    void HideTheDialog();

private slots:
    void on_CloseButton_clicked();

    void on_ExecuteButton_clicked();

    void on_CancelButton_clicked();

    void on_SelectBiasFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_SelectFlatFolderButton_clicked();

    void on_SelectImageFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked(bool checked);

    void on_Binning2x2RadioButton_clicked(bool checked);

    void on_Binning3x3RadioButton_clicked(bool checked);

    void on_UseROICheckBox_clicked(bool checked);

private:
    Ui::SingleSettingsDialog *ui;
};

#endif // SINGLESETTINGSDIALOG_H
