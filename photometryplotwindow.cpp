#include "photometryplotwindow.h"
#include "ui_photometryplotwindow.h"
#include "externs.h"
#include "doroutines.h"
#include "mainwindow.h"

extern MainWindow *mainWindow;

PhotometryPlotWindow::PhotometryPlotWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PhotometryPlotWindow)
{
    ui->setupUi(this);
    this->setWindowFlags(this->windowFlags() & ~Qt::WindowStaysOnTopHint);
    filterSet[B_FILTER_INDEX] = 'B'; filterSet[V_FILTER_INDEX] = 'V';
    filterSet[R_FILTER_INDEX] = 'R'; filterSet[I_FILTER_INDEX] = 'I';
    VSNum = 0;
    ui->VarStarSpinBox->setValue(VSNum);
    CSNum = 1;
    ui->CompStarSpinBox->setValue(CSNum);
    KSNum = 2;
    ui->CheckStarSpinBox->setValue(KSNum);
    plotB = true;
    ui->BCheckBox->setChecked(plotB);
    plotV = true;
    ui->VCheckBox->setChecked(plotV);
    plotR = true;
    ui->RCheckBox->setChecked(plotR);
    plotI = true;
    ui->ICheckBox->setChecked(plotI);
    timeAxis = 1;
    ui->HJDRadioButton->setChecked(true);
    ui->ShowErrorBarsCheckBox->setChecked(true);
    showErrorBars = true;
    photHead = nullptr;
    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
        sumKC[i] = 0.0;
        sumKCSq[i] = 0.0;
        numPoints[i] = 0;
    }

    InitGraphs();
    WindowIsShown = false;
}


void PhotometryPlotWindow::InitGraphs() {

    // Delete any previously defined structures

    ui->VCCustomPlot->clearGraphs();
    ui->KCCustomPlot->clearGraphs();

    // Define new graph structures

    QColor Color[4];
    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);
    Color[2] = QColor(Qt::GlobalColor::red);
    Color[3] = QColor(Qt::GlobalColor::gray);

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
        char name[20];
        sprintf(name, "Filter %c", filterSet[i]);
        ui->VCCustomPlot->addGraph();
        ui->VCCustomPlot->graph(i)->setName(name);
        ui->VCCustomPlot->graph(i)->setPen(QPen(Color[i]));
        ui->VCCustomPlot->graph(i)->setLineStyle(QCPGraph::lsNone);
        ui->VCCustomPlot->graph(i)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[i], Color[i], 4));
        ui->KCCustomPlot->addGraph();
        ui->KCCustomPlot->graph(i)->setName(name);
        ui->KCCustomPlot->graph(i)->setPen(QPen(Color[i]));
        ui->KCCustomPlot->graph(i)->setLineStyle(QCPGraph::lsNone);
        ui->KCCustomPlot->graph(i)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[i], Color[i], 4));
    }
    ui->VCCustomPlot->legend->setVisible(true);
    ui->VCCustomPlot->legend->setFont(QFont("Helvetica",9));
    ui->VCCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->VCCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->VCCustomPlot->xAxis->setNumberFormat("f");
    ui->VCCustomPlot->xAxis->setNumberPrecision(3);
    ui->VCCustomPlot->xAxis->moveRange(-10);
    // make top right axes clones of bottom left axes. Looks prettier:
    ui->VCCustomPlot->axisRect()->setupFullAxesBox();
    ui->VCCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);

    ui->KCCustomPlot->legend->setVisible(true);
    ui->KCCustomPlot->legend->setFont(QFont("Helvetica",9));
    ui->KCCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->KCCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->KCCustomPlot->xAxis->setNumberFormat("f");
    ui->KCCustomPlot->xAxis->setNumberPrecision(3);
    ui->KCCustomPlot->xAxis->moveRange(-10);
    char title[160];
    sprintf(title, "%s V-C Graph", ccd->Image.ObjectName);
    QCPTextElement *VCTitle = new QCPTextElement(ui->VCCustomPlot, title, QFont("sans", 17, QFont::Bold));
    if (ui->VCCustomPlot->plotLayout()->rowCount() == 1) {
        ui->VCCustomPlot->plotLayout()->insertRow(0);
        ui->VCCustomPlot->plotLayout()->addElement(0, 0, VCTitle);
    }
    sprintf(title, "%s K-C Graph", ccd->Image.ObjectName);
    QCPTextElement *KCTitle = new QCPTextElement(ui->KCCustomPlot, title, QFont("sans", 17, QFont::Bold));
    if (ui->KCCustomPlot->plotLayout()->rowCount() == 1) {
        ui->KCCustomPlot->plotLayout()->insertRow(0);
        ui->KCCustomPlot->plotLayout()->addElement(0, 0, KCTitle);
    }
    ui->VCCustomPlot->yAxis->setLabel("V-C (mags)");
    ui->KCCustomPlot->yAxis->setLabel("K-C (mags)");
    switch (timeAxis) {
        case TIME_AXIS_HJD:
            ui->VCCustomPlot->xAxis->setLabel("HJD (days)");
            ui->KCCustomPlot->xAxis->setLabel("HJD (days)");
            break;
        case TIME_AXIS_PHASE:
            ui->VCCustomPlot->xAxis->setLabel("Phase");
            ui->KCCustomPlot->xAxis->setLabel("Phase");
            break;
        case TIME_AXIS_UT:
            ui->VCCustomPlot->xAxis->setLabel("UT (hours)");
            ui->KCCustomPlot->xAxis->setLabel("UT (hours)");
            break;
    }
    // make top right axes clones of bottom left axes. Looks prettier:
    ui->KCCustomPlot->axisRect()->setupFullAxesBox();
    ui->KCCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            VCErrorBars[i] = new QCPErrorBars(ui->VCCustomPlot->xAxis, ui->VCCustomPlot->yAxis);
            VCErrorBars[i]->removeFromLegend();
            VCErrorBars[i]->setAntialiased(false);
            VCErrorBars[i]->setDataPlottable(ui->VCCustomPlot->graph(i));
            VCErrorBars[i]->setPen(QPen(QColor(180,180,180)));
            KCErrorBars[i] = new QCPErrorBars(ui->KCCustomPlot->xAxis, ui->KCCustomPlot->yAxis);
            KCErrorBars[i]->removeFromLegend();
            KCErrorBars[i]->setAntialiased(false);
            KCErrorBars[i]->setDataPlottable(ui->KCCustomPlot->graph(i));
            KCErrorBars[i]->setPen(QPen(QColor(180,180,180)));
    }

    ClearStats();
}

PhotometryPlotWindow::~PhotometryPlotWindow()
{
    delete ui;
}

void PhotometryPlotWindow::on_CloseButton_clicked() {

    hide();
}


void PhotometryPlotWindow::ShowTheWindow() {

    show();
}


void PhotometryPlotWindow::HideTheWindow() {

    hide();
}

void PhotometryPlotWindow::ClearStats() {

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
        sumKC[i] = sumKCSq[i] = 0.0;
        numPoints[i]= 0;
    }
}

void PhotometryPlotWindow::AddGraphPoint(DIFFPHOT *dptr, bool addToList) {

    double diffVC, diffKC;
    int iFilter;
    double ncycles, phase, period, epoch, x;
    double VCErr, KCErr;
    OBJECT object;
    bool havePeriod;
    char Message[500];

    if (! GetObjectInfo(ccd->Image.ObjectName, &object)) {
        havePeriod = false;
    } else {
        period = object.Period;
        epoch = object.Epoch;
        havePeriod = ((period > 0.0) && (period < 40000.0));  // some reasonable range in days
    }

    diffVC = dptr->Mag[VSNum] - dptr->Mag[CSNum];
    diffKC = dptr->Mag[KSNum] - dptr->Mag[CSNum];

    x = dptr->HJD - 2400000.5;
    if ((x < 59000.0) || (x > 70000.0)) {
        sprintf(Message, "WARNING - MJD is out of range: %lf, point not plotted.", x);
        mainWindow->StatusPrint(Message);
    }
    if (timeAxis == 0) {
        if (havePeriod) {
            ncycles = (dptr->HJD -  epoch)/period;
            phase = ncycles - floor(ncycles);
            x = phase;
        }
     } else if (timeAxis == 1){
         x = dptr->HJD - 2400000.5;
     } else if (timeAxis == 2) {
         x = dptr->UT;
     }

    iFilter = MapFilterToIndex[int(dptr->Filter - 'A')];

    VCErr = sqrt(dptr->MagErr[VSNum]*dptr->MagErr[VSNum] + dptr->MagErr[CSNum]*dptr->MagErr[CSNum]);
    KCErr = sqrt(dptr->MagErr[KSNum]*dptr->MagErr[KSNum] + dptr->MagErr[CSNum]*dptr->MagErr[CSNum]);
    ui->VCCustomPlot->graph(iFilter)->addData(x,-diffVC);
    if (showErrorBars)
        VCErrorBars[iFilter]->addData(VCErr);
    ui->VCCustomPlot->rescaleAxes();
    ui->VCCustomPlot->replot();
    ui->KCCustomPlot->graph(iFilter)->addData(x,-diffKC);
    if (showErrorBars)
        KCErrorBars[iFilter]->addData(KCErr);
    ui->KCCustomPlot->rescaleAxes();
    ui->KCCustomPlot->replot();

    // Compute mean and rms's of check-comp

    sumKC[iFilter] += diffKC;
    sumKCSq[iFilter] += diffKC*diffKC;
    numPoints[iFilter]++;

    double mean = sumKC[iFilter]/numPoints[iFilter];
    double rms = sqrt(sumKCSq[iFilter]/numPoints[iFilter] - mean*mean);
    photometryPlotWindow->SetMeansRMSs(mean, rms, iFilter);

    // Add to phot list so we can replot if necessary

    if (addToList) {
        DIFFPHOT *newDPPtr;
        newDPPtr = (DIFFPHOT *) malloc(sizeof(DIFFPHOT));
        memcpy(newDPPtr, dptr, sizeof(DIFFPHOT));
        newDPPtr->next = nullptr;
        newDPPtr->prev = nullptr;
        if (photHead == nullptr) {
            photHead = newDPPtr;
            photTail = newDPPtr;
        } else {
            photTail->next = newDPPtr;
            newDPPtr->prev = photTail;
            photTail = newDPPtr;
        }
    }
}


void PhotometryPlotWindow::UpdateGraphs() {

    InitGraphs();
    DoPhotPlot(photHead);
}


void PhotometryPlotWindow::on_BCheckBox_clicked(bool checked) {

    plotB = checked;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_VCheckBox_clicked(bool checked) {

    plotV = checked;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_RCheckBox_clicked(bool checked) {

    plotR = checked;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_ICheckBox_clicked(bool checked) {

    plotI = checked;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_VarStarSpinBox_valueChanged(int arg1) {

    VSNum = arg1;
    ClearStats();
    UpdateGraphs();
}


void PhotometryPlotWindow::on_CompStarSpinBox_valueChanged(int arg1) {

    CSNum = arg1;
    ClearStats();
    UpdateGraphs();
}


void PhotometryPlotWindow::on_CheckStarSpinBox_valueChanged(int arg1) {

    KSNum = arg1;
    ClearStats();
    UpdateGraphs();
}


void PhotometryPlotWindow::on_UTRadioButton_clicked(bool checked) {

    if (checked)
        timeAxis = TIME_AXIS_UT;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_HJDRadioButton_clicked(bool checked) {

    if (checked)
        timeAxis = TIME_AXIS_HJD;
    UpdateGraphs();
}


void PhotometryPlotWindow::on_PhaseRadioButton_clicked(bool checked) {

    if (checked)
        timeAxis = TIME_AXIS_PHASE;
    UpdateGraphs();
}

void PhotometryPlotWindow::SetMeansRMSs(double mean, double rms, int whichFilter) {

    char buffer[100];

    sprintf(buffer, "%c: %6.3f +/- %6.3f", filterSet[whichFilter], mean, rms);

    switch(whichFilter) {
        case B_FILTER_INDEX: // B
            ui->BRMSLabel->setText(buffer);
            break;
        case V_FILTER_INDEX: // V
            ui->VRMSLabel->setText(buffer);
            break;
        case R_FILTER_INDEX: // R
            ui->RRMSLabel->setText(buffer);
            break;
        case I_FILTER_INDEX: // I
            ui->IRMSLabel->setText(buffer);
    }

}

void PhotometryPlotWindow::on_ClearButton_clicked() {

    ClearPhotList();
    InitGraphs();
}


void PhotometryPlotWindow::ClearPhotList() {

    DIFFPHOT *pptr, *next;

    pptr = photHead;
    while (pptr != nullptr) {
        next = pptr->next;
        free(pptr);
        pptr = next;
    }
    photHead = photTail = nullptr;
}

