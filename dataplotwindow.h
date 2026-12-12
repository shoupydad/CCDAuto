#ifndef DATAPLOTWINDOW_H
#define DATAPLOTWINDOW_H

#include <QDialog>
//#include <QScatterSeries>
//#include <QLineSeries>
//#include <QChart>
//#include <QChartGlobal>
//#include <QValueAxis>

//QT_CHARTS_USE_NAMESPACE

namespace Ui {
class DataPlotWindow;
}

class DataPlotWindow : public QDialog
{
    Q_OBJECT

public:
    explicit DataPlotWindow(QWidget *parent = nullptr);
    ~DataPlotWindow();

    void ShowTheWindow();
    void HideTheWindow();
    void AddDataPointData(double x, double y);
    void AddDataPointFit(double x, double y);
    void SetXAxisLabel(const char *label);
    void SetYAxisLabel(const char *label);
    void SetTitle(const char *title);
    void SetDataSeriesName(const char *name);
    void SetFitSeriesName(const char *name);
    void InitGraphs(const char *title, const char *xAxisLabel, const char *yAxisLabel);
    void FinishGraphs();

private slots:
    void on_CloseButton_clicked();

private:
    Ui::DataPlotWindow *ui;
};

#endif // DATAPLOTWINDOW_H
