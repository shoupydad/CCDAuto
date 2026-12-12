#ifndef SPECTRAOBJECTDIALOG_H
#define SPECTRAOBJECTDIALOG_H

#include <QDialog>

#include "types.h"

namespace Ui {
class SpectraObjectDialog;
}

class SpectraObjectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SpectraObjectDialog(QWidget *parent = nullptr);
    ~SpectraObjectDialog();

    void ShowTheDialog(SPECTRASERIESSETTINGS *settings);
    void HideTheDialog();
    void SetSettings(SPECTRASERIESSETTINGS *settings);
    void GetSettings(SPECTRASERIESSETTINGS *settings);

private slots:

    void on_SelectBiasFolderButton_clicked();

    void on_SelectDarkFolderButton_clicked();

    void on_Binning1x1RadioButton_clicked(bool checked);

    void on_Binning2x2RadioButton_clicked(bool checked);

    void on_Binning3x3RadioButton_clicked(bool checked);

    void on_OkayButton_clicked();

    void on_ExecuteButton_clicked();

    void on_CancelButton_clicked();

    void on_SelectFlatFolderButton_clicked();

    void on_SelectSpectraFolderButton_clicked();

private:
    Ui::SpectraObjectDialog *ui;

    SPECTRASERIESSETTINGS *settingsPtr;
    CCD *ccdPtr;
};

#endif // SPECTRAOBJECTDIALOG_H
