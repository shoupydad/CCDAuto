#include "dataplotwindow.h"
#include "ui_dataplotwindow.h"
#include <QScatterSeries>
#include <QLineSeries>
#include <QChart>
#include <QChartGlobal>
#include <QValueAxis>

DataPlotWindow::DataPlotWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DataPlotWindow)
{
    ui->setupUi(this);
}

DataPlotWindow::~DataPlotWindow()
{
    delete ui;
}

void DataPlotWindow::on_CloseButton_clicked() {

    hide();
}


void DataPlotWindow::ShowTheWindow() {

    FinishGraphs();
    show();
}


void DataPlotWindow::HideTheWindow() {

    hide();
}


void DataPlotWindow::InitGraphs(const char *title, const char *xAxisLabel, const char *yAxisLabel) {

    // Delete any previously defined structures

    ui->DataCustomPlot->clearGraphs();

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);

    ui->DataCustomPlot->addGraph();
    ui->DataCustomPlot->graph(0)->setName("Data");
    ui->DataCustomPlot->graph(0)->setPen(QPen(Color[0]));
    ui->DataCustomPlot->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->DataCustomPlot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->DataCustomPlot->addGraph();

    ui->DataCustomPlot->graph(1)->setName("Fit");
    ui->DataCustomPlot->graph(1)->setPen(QPen(Color[1]));
    ui->DataCustomPlot->graph(1)->setLineStyle(QCPGraph::lsLine);
    ui->DataCustomPlot->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot->legend->setVisible(true);
    ui->DataCustomPlot->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot->xAxis->setNumberFormat("f");
    ui->DataCustomPlot->xAxis->setNumberPrecision(1);
    ui->DataCustomPlot->xAxis->moveRange(-10);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);

    QCPTextElement *VCTitle = new QCPTextElement(ui->DataCustomPlot, title, QFont("sans", 17, QFont::Bold));
    if (ui->DataCustomPlot->plotLayout()->rowCount() == 1) {
        ui->DataCustomPlot->plotLayout()->insertRow(0);
        ui->DataCustomPlot->plotLayout()->addElement(0, 0, VCTitle);
    }
//    delete VCTitle;
    ui->DataCustomPlot->yAxis->setLabel(yAxisLabel);
    ui->DataCustomPlot->xAxis->setLabel(xAxisLabel);
}


void DataPlotWindow::FinishGraphs() {

    ui->DataCustomPlot->rescaleAxes();
    ui->DataCustomPlot->replot();
}


void DataPlotWindow::AddDataPointData(double x, double y) {

    ui->DataCustomPlot->graph(0)->addData(x, y);
}


void DataPlotWindow::AddDataPointFit(double x, double y) {

    ui->DataCustomPlot->graph(1)->addData(x, y);
//    ui->DataCustomPlot->rescaleAxes();
//    ui->DataCustomPlot->replot();
}


