#ifndef PHOTOMETRYPLOTWINDOW_H
#define PHOTOMETRYPLOTWINDOW_H

#include <QDialog>
//#include <QScatterSeries>
//#include <QValueAxis>
#include "qcustomplot.h"
#include "types.h"


//QT_CHARTS_USE_NAMESPACE

namespace Ui {
class PhotometryPlotWindow;
}

class PhotometryPlotWindow : public QDialog
{
    Q_OBJECT

public:
    explicit PhotometryPlotWindow(QWidget *parent = nullptr);
    ~PhotometryPlotWindow();

    void ShowTheWindow();
    void HideTheWindow();
    void AddGraphPoint(DIFFPHOT *dptr, bool addToList);
    void InitGraphs();
    void UpdateGraphs();
    void SetMeansRMSs(double mean, double rms, int whichFilter);
    void ClearPhotList();
    void ClearStats();

    bool WindowIsShown;
    int VSNum;
    int CSNum;
    int KSNum;
    int  timeAxis;

private slots:
    void on_CloseButton_clicked();

    void on_BCheckBox_clicked(bool checked);

    void on_VCheckBox_clicked(bool checked);

    void on_RCheckBox_clicked(bool checked);

    void on_ICheckBox_clicked(bool checked);

    void on_VarStarSpinBox_valueChanged(int arg1);

    void on_CompStarSpinBox_valueChanged(int arg1);

    void on_CheckStarSpinBox_valueChanged(int arg1);

    void on_UTRadioButton_clicked(bool checked);

    void on_HJDRadioButton_clicked(bool checked);

    void on_PhaseRadioButton_clicked(bool checked);

    void on_ClearButton_clicked();

private:
    Ui::PhotometryPlotWindow *ui;
    char filterSet[5];
    bool plotB;
    bool plotV;
    bool plotR;
    bool plotI;
    bool showErrorBars;
    bool whichQuants[5];
    int  whichStar;
    double sumKC[MAXNUMPHOTFILTERS];
    double sumKCSq[MAXNUMPHOTFILTERS];
    int numPoints[MAXNUMPHOTFILTERS];
    QCPErrorBars *VCErrorBars[4];
    QCPErrorBars *KCErrorBars[4];

    DIFFPHOT *photHead;
    DIFFPHOT *photTail;
};

#endif // PHOTOMETRYPLOTWINDOW_H
