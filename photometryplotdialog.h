#ifndef PHOTOMETRYPLOTDIALOG_H
#define PHOTOMETRYPLOTDIALOG_H

#include <QDialog>

namespace Ui {
class PhotometryPlotDialog;
}

class PhotometryPlotDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PhotometryPlotDialog(QWidget *parent = nullptr);
    ~PhotometryPlotDialog();

private:
    Ui::PhotometryPlotDialog *ui;
};

#endif // PHOTOMETRYPLOTDIALOG_H
