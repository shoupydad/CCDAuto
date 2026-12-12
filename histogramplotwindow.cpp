#include "histogramplotwindow.h"
#include "ui_histogramplotwindow.h"
#include "externs.h"

HistogramPlotWindow::HistogramPlotWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::HistogramPlotWindow)
{
    ui->setupUi(this);
    lightSeries = nullptr;
    darkSeries  = nullptr;
    Xaxis = nullptr;
    Yaxis = nullptr;
}

HistogramPlotWindow::~HistogramPlotWindow()
{
    delete ui;
}

void HistogramPlotWindow::on_CloseButton_clicked() {

    hide();
}


void HistogramPlotWindow::ShowTheWindow(CCD *ccdPtr) {

    QColor lightColor = QColor(Qt::GlobalColor::blue);
    QColor darkColor  = QColor(Qt::GlobalColor::black);

    int Hist[1000], i, nPixels;
    unsigned short *pptr;
    int val, index;
    FRAME *framePtr;

    ClearSeries();

    // Histogram light frame

    framePtr = &ccdPtr->Image.light_frame;
    nPixels = framePtr->h * framePtr->w;

    for (i = 0; i<1000; i++) Hist[i] = 0;
    pptr = framePtr->frame;
    if (pptr != nullptr) {
        AddDataPointLight(0.0,0.0);
        for (i = 0; i<nPixels; i++) {
            val = *pptr++;
            index = int(val / IMAGE_HIST_BIN_SIZE);
            if (index > 999)
                index = 999;
            Hist[index]++;
        }
        for (i = 0; i<1000; i++) {
            if (Hist[i] <= 0) Hist[i] = 1;
            AddDataPointLight(i*IMAGE_HIST_BIN_SIZE, double(Hist[i]));
            AddDataPointLight((i+1)*IMAGE_HIST_BIN_SIZE, Hist[i]);
        }
        AddDataPointLight((i-1)*IMAGE_HIST_BIN_SIZE, 0.0);
    }

    // Histogram dark frame

    framePtr = &ccdPtr->Image.dark_frame;
    nPixels = framePtr->h * framePtr->w;

    for (i = 0; i<1000; i++) Hist[i] = 0;
    pptr = framePtr->frame;
    if (pptr == nullptr) {
        AddDataPointDark(0.0,0.0);
        for (i = 0; i<nPixels; i++) {
            val = *pptr++;
            index = int(val / IMAGE_HIST_BIN_SIZE);
            if (index > 999)
                index = 999;
            Hist[index]++;
        }
        for (i = 0; i<1000; i++) {
            if (Hist[i] <= 0) Hist[i] = 1;
            AddDataPointDark(i*IMAGE_HIST_BIN_SIZE, double(Hist[i]));
            AddDataPointDark((i+1)*IMAGE_HIST_BIN_SIZE, Hist[i]);
        }
        AddDataPointDark((i-1)*IMAGE_HIST_BIN_SIZE, 0.0);
    }    

    lightSeries->setColor(lightColor);
    darkSeries->setColor(darkColor);
    ui->HistChartView->chart()->addSeries(lightSeries);
    ui->HistChartView->chart()->addSeries(darkSeries);
    Xaxis->setLabelFormat("%g");
//    Xaxis->setBase(8.0);
    Xaxis->setMinorTickCount(-1);
    Xaxis->setTitleText(xAxisLabel);
    Yaxis->setLabelFormat("%g");
//    Yaxis->setBase(10.0);
    Yaxis->setMinorTickCount(-1);
    Yaxis->setTitleText(yAxisLabel);
    ui->HistChartView->chart()->addAxis(Xaxis, Qt::AlignBottom);
    ui->HistChartView->chart()->addAxis(Yaxis, Qt::AlignLeft);
    lightSeries->attachAxis(Xaxis);
    lightSeries->attachAxis(Yaxis);
    ui->HistChartView->setRenderHint(QPainter::Antialiasing);
    SetXAxisLabel("Pixel Value (ADU)");
    SetYAxisLabel("Frequency (# of pixels)");

    show();
}


void HistogramPlotWindow::HideTheWindow() {

    hide();
}


void HistogramPlotWindow::ClearSeries() {

    if (lightSeries != nullptr) {
        ui->HistChartView->chart()->removeAllSeries();
        ui->HistChartView->chart()->removeAxis(Xaxis);
        ui->HistChartView->chart()->removeAxis(Yaxis);
    }
    if (Xaxis != nullptr)
        delete Xaxis;
    if (Yaxis != nullptr)
        delete Yaxis;
    lightSeries = new QLineSeries(this);
    darkSeries = new QLineSeries(this);
    Xaxis = new QValueAxis(this);
    Yaxis = new QValueAxis(this);
    histogramPlotWindow->SetLightSeriesName("Imaging Light Frame");
    histogramPlotWindow->SetDarkSeriesName("Imaging Dark Frame");
}


void HistogramPlotWindow::AddDataPointLight(double x, double y) {

    lightSeries->append(x, y);
}


void HistogramPlotWindow::AddDataPointDark(double x, double y) {

    darkSeries->append(x, y);
}


void HistogramPlotWindow::SetXAxisLabel(const char *label) {

    strncpy(xAxisLabel, label, sizeof(xAxisLabel));
}


void HistogramPlotWindow::SetYAxisLabel(const char *label) {

    strncpy(yAxisLabel, label, sizeof(yAxisLabel));
}


void HistogramPlotWindow::SetLightSeriesName(const char *name) {

    lightSeries->setName(name);
}


void HistogramPlotWindow::SetDarkSeriesName(const char *name) {

    darkSeries->setName(name);
}


void HistogramPlotWindow::SetTitle(const char *title) {

    ui->HistChartView->chart()->setTitle(title);
}
