#ifndef CALIBRATEINSTRUMENTSELECTORDIALOG_H
#define CALIBRATEINSTRUMENTSELECTORDIALOG_H

#include <QDialog>

namespace Ui {
class CalibrateInstrumentSelectorDialog;
}

class CalibrateInstrumentSelectorDialog : public QDialog
{
    Q_OBJECT

public:

    explicit CalibrateInstrumentSelectorDialog(QWidget *parent = nullptr);
    ~CalibrateInstrumentSelectorDialog();

    void ShowTheDialog();

private slots:

    void on_buttonBox_accepted();

    void on_buttonBox_rejected();

    void on_StepButton_clicked();

    void on_SetButton_clicked();

private:

    Ui::CalibrateInstrumentSelectorDialog *ui;

    void SetParms();
    void GetParms();
};

#endif // CALIBRATEINSTRUMENTSELECTORDIALOG_H
