#ifndef FLATFRAMEDIALOG_H
#define FLATFRAMEDIALOG_H

#include <QDialog>
#include "types.h"

namespace Ui {
class FlatFrameDialog;
}

class FlatFrameDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FlatFrameDialog(QWidget *parent = nullptr);
    ~FlatFrameDialog();

    void ShowTheDialog(FLATFRAMESETTINGS *settings);
    void HideTheDialog();
    void GetFlatFrameSettings(FLATFRAMESETTINGS *settings);
    void SetFlatFrameSettings(FLATFRAMESETTINGS *settings);

private slots:
    void on_OkayButton_clicked();

    void on_ExecuteButton_clicked();

    void on_CancelButton_clicked();

    void on_SelectBiasFolderButton_clicked();

    void on_SelectFlatFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked(bool checked);

    void on_Binning2x2RadioButton_clicked(bool checked);

    void on_Binning3x3RadioButton_clicked(bool checked);

private:
    Ui::FlatFrameDialog *ui;
    FLATFRAMESETTINGS *flatFrameSettingsSavePtr;
};

#endif // FLATFRAMEDIALOG_H
