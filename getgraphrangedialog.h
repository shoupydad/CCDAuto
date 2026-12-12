#ifndef GETGRAPHRANGEDIALOG_H
#define GETGRAPHRANGEDIALOG_H

#include <QDialog>
#include <QAbstractButton>

namespace Ui {
class GetGraphRangeDialog;
}

class GetGraphRangeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GetGraphRangeDialog(QWidget *parent = nullptr);
    ~GetGraphRangeDialog();

    bool GetGraphRange(double *minX, double *maxX, double *minY, double *maxY);

private slots:

    void on_MainButtonBox_clicked(QAbstractButton *button);

private:
    Ui::GetGraphRangeDialog *ui;
};

#endif // GETGRAPHRANGEDIALOG_H
