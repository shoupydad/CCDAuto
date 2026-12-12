#ifndef SERIESSETTINGSDIALOG_H
#define SERIESSETTINGSDIALOG_H

#include <QDialog>
#include "types.h"
#include "mainwindow.h"

namespace Ui {
class SeriesSettingsDialog;
}

class SeriesSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SeriesSettingsDialog(QWidget *parent = nullptr);
    ~SeriesSettingsDialog();

    void ShowTheDialog(CCD *ccd, SERIESSETTINGS *settings);
    void HideTheDialog();
    void GetSeriesSettings(SERIESSETTINGS *settings);
    void SetSeriesSettings(SERIESSETTINGS *settings);

private slots:
    void on_OkayButton_clicked();

    void on_CancelButton_clicked();

    void on_ExecuteButton_clicked();

    void on_SelectBiasFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_SelectFlatFolderButton_clicked();

    void on_SelectImageFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked(bool checked);

    void on_Binning2x2RadioButton_clicked(bool checked);

    void on_Binning3x3RadioButton_clicked(bool checked);

private:
    Ui::SeriesSettingsDialog *ui;
    SERIESSETTINGS *settingsPtr;
    CCD *ccdPtr;
};

#endif // SERIESSETTINGSDIALOG_H
