#ifndef EDITINSTRUMENTSELECTORPORTSDIALOG_H
#define EDITINSTRUMENTSELECTORPORTSDIALOG_H

#include <QDialog>

namespace Ui {
class EditInstrumentSelectorPortsDialog;
}

class EditInstrumentSelectorPortsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EditInstrumentSelectorPortsDialog(QWidget *parent = nullptr);
    ~EditInstrumentSelectorPortsDialog();

    void ShowTheDialog();

private slots:
    void on_MainButtonBox_accepted();

    void on_MainButtonBox_rejected();

private:
    Ui::EditInstrumentSelectorPortsDialog *ui;
};

#endif // EDITINSTRUMENTSELECTORPORTSDIALOG_H
