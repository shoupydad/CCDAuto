#ifndef HISTOGRAMPLOTWINDOW_H
#define HISTOGRAMPLOTWINDOW_H

#include <QDialog>
#include <QLineSeries>
#include <QChart>
#include <QChartGlobal>
#include <QValueAxis>
#include <QLogValueAxis>
#include "types.h"

//QT_CHARTS_USE_NAMESPACE

namespace Ui {
class HistogramPlotWindow;
}

class HistogramPlotWindow : public QDialog
{
    Q_OBJECT

public:
    explicit HistogramPlotWindow(QWidget *parent = nullptr);
    ~HistogramPlotWindow();

    void ShowTheWindow(CCD *ccdPtr);
    void HideTheWindow();
    void AddDataPointLight(double x, double y);
    void AddDataPointDark(double x, double y);
    void ClearSeries();
    void SetXAxisLabel(const char *label);
    void SetYAxisLabel(const char *label);
    void SetTitle(const char *title);
    void SetLightSeriesName(const char *name);
    void SetDarkSeriesName(const char *name);

private slots:
    void on_CloseButton_clicked();

private:
    Ui::HistogramPlotWindow *ui;
    QLineSeries *lightSeries;
    QLineSeries *darkSeries;
    QValueAxis *Xaxis;
    QValueAxis *Yaxis;
    char xAxisLabel[160];
    char yAxisLabel[160];
};

#endif // HISTOGRAMPLOTWINDOW_H
