#include <stdio.h>
#include <gsl/gsl_fit.h>
#include "photometrytransformsdialog.h"
#include "ui_photometrytransformsdialog.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

PhotometryTransformsDialog::PhotometryTransformsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PhotometryTransformsDialog)
{
    ui->setupUi(this);
    this->setWindowFlags(this->windowFlags() & ~Qt::WindowStaysOnTopHint);

    // Init coefficents as invalid

    for (int i=0; i<MAXNUMPHOTFILTERS; i++)
        transCoeff.valid[i] = airMassCoeffs.Valid[i] = false;

    mainWindow->standardStarHead = nullptr;
    instrumentStarHead = nullptr;
    filterName[0] = 'B';
    filterName[1] = 'V';
    filterName[2] = 'R';
    filterName[3] = 'I';
    dataColor = QColor(Qt::GlobalColor::blue);
    fitColor  = QColor(Qt::GlobalColor::black);

    // Define new graph structures

    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);
    Color[2] = QColor(Qt::GlobalColor::red);
    Color[3] = QColor(Qt::GlobalColor::gray);

    // setup pointers to graphs

    MagvsAM[0] = ui->BvsXCustomPlot;
    MagvsAM[1] = ui->VvsXCustomPlot;
    MagvsAM[2] = ui->RvsXCustomPlot;
    MagvsAM[3] = ui->IvsXCustomPlot;
    MagKvsColor[0] = ui->BKvsColorCustomPlot;
    MagKvsColor[1] = ui->VKvsColorCustomPlot;
    MagKvsColor[2] = ui->RKvsColorCustomPlot;
    MagKvsColor[3] = ui->IKvsColorCustomPlot;
    MagZeroPoint[0] = ui->BZeroPointCustomPlot;
    MagZeroPoint[1] = ui->VZeroPointCustomPlot;
    MagZeroPoint[2] = ui->RZeroPointCustomPlot;
    MagZeroPoint[3] = ui->IZeroPointCustomPlot;
    CorrectedMagResid[0] = ui->BCorrectedMagResidualsCustomPlot;
    CorrectedMagResid[1] = ui->VCorrectedMagResidualsCustomPlot;
    CorrectedMagResid[2] = ui->RCorrectedMagResidualsCustomPlot;
    CorrectedMagResid[3] = ui->ICorrectedMagResidualsCustomPlot;

    // Connect slot to signal of clicking on a graph point

    connect(MagZeroPoint[0], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(MagBZeroPointGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagZeroPoint[1], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(MagVZeroPointGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagZeroPoint[2], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(MagRZeroPointGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagZeroPoint[3], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(MagIZeroPointGraphClicked(QCPAbstractPlottable*,int)));
    connect(ui->ColorTransformCustomPlot, SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(ColorTransformGraphClicked(QCPAbstractPlottable*,int)));

    connect(MagvsAM[0], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(BvsAMGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagvsAM[1], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(VvsAMGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagvsAM[2], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(RvsAMGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagvsAM[3], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(IvsAMGraphClicked(QCPAbstractPlottable*,int)));

    connect(MagKvsColor[0], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(BKvsColorGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagKvsColor[1], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(VKvsColorGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagKvsColor[2], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(RKvsColorGraphClicked(QCPAbstractPlottable*,int)));
    connect(MagKvsColor[3], SIGNAL(plottableClick(QCPAbstractPlottable*,int,QMouseEvent*)), this, SLOT(IKvsColorGraphClicked(QCPAbstractPlottable*,int)));
}


PhotometryTransformsDialog::~PhotometryTransformsDialog()
{
    delete ui;
}


void PhotometryTransformsDialog::ShowTheDialog() {

    char buffer[200];
    STANDARDFIELD *sptr;

    strncpy(buffer, STANDARD_FIELDS_FILENAME, sizeof(buffer));
    if (! SetupStandardFields(buffer))
        return;

    // Put field names into combo box

    sptr = standardFieldHead;
    while (sptr != nullptr) {
        ui->StandardFieldComboBox->addItem(sptr->name);
        sptr = sptr->next;
    }

    // Put instrument star names into combo box

    SetStarAUIDList(instrumentStarHead);

    show();
}


void PhotometryTransformsDialog::on_CloseButton_clicked() {

    hide();
}


void PhotometryTransformsDialog::AddDataPointData(int whichPlot, double x, double y, double yErr) {

    char title[200];
    if (whichPlot >= 0) {
        if (whichPlot < 4) {
            MagvsAM[whichPlot]->graph(0)->addData(x,y);
            MagvsXErrorBars[whichPlot]->addData(yErr);
        } else if (whichPlot < 8) {
            MagKvsColor[whichPlot-4]->graph(0)->addData(x,y);
            MagKvsColorErrorBars[whichPlot-4]->addData(yErr);
        } else if (whichPlot == 8) {
            ui->ColorTransformCustomPlot->graph(0)->addData(x,y);
            ColorTransformErrorBars->addData(yErr);
        } else if (whichPlot == 9) {
            ui->ColorTransformResidCustomPlot->graph(0)->addData(x,y);
            ColorTransformResidErrorBars->addData(yErr);
        } else if (whichPlot < 14) {
            MagZeroPoint[whichPlot-10]->graph(0)->addData(x,y);
            MagZeroPointErrorBars[whichPlot-10]->addData(yErr);
        }
    } else {
        whichPlot = abs(whichPlot);
        QString qString = ui->StarAUIDComboBox->currentText();
        QByteArray ba = qString.toLocal8Bit();
        char *AUID = ba.data();
        if (whichPlot < 4) {
            for (int i=0; i<4; i++) {
                sprintf(title, "Instr. %c Mag Airmass (%s)", filterName[i], AUID);
                MagvsAMTitle[i]->setText(title);
                MagvsAM[i]->plotLayout()->remove(MagvsAM[i]->plotLayout()->element(0,0));
                MagvsAM[i]->plotLayout()->addElement(0,0,MagvsAMTitle[i]);
                MagvsAM[i]->rescaleAxes();
                MagvsAM[i]->replot();
            }
        } else if (whichPlot < 8) {
            for (int i=0; i<4; i++) {
                MagKvsColor[i]->rescaleAxes();
                MagKvsColor[i]->replot();
            }
        } else if (whichPlot == 8) {
            ui->ColorTransformCustomPlot->rescaleAxes();
            ui->ColorTransformCustomPlot->replot();
            ui->ColorTransformResidCustomPlot->rescaleAxes();
            ui->ColorTransformResidCustomPlot->replot();
        } else if (whichPlot < 14) {
            for (int i=0; i<4; i++) {
                MagZeroPoint[i]->rescaleAxes();
                MagZeroPoint[i]->replot();
            }
        }
    }
}


void PhotometryTransformsDialog::AddDataPointFit(int whichPlot, double x, double y) {

    if (whichPlot < 4) {
        MagvsAM[whichPlot]->graph(1)->addData(x,y);
    } else if (whichPlot < 8) {
        MagKvsColor[whichPlot-4]->graph(1)->addData(x,y);
    } else if (whichPlot == 8) {
        ui->ColorTransformCustomPlot->graph(1)->addData(x,y);
    } else if (whichPlot == 9) {
    } else if (whichPlot < 14) {
        MagZeroPoint[whichPlot-10]->graph(1)->addData(x,y);
    }
}


void PhotometryTransformsDialog::SetXAxisLabel(int whichPlot, const char *label) {

    Q_UNUSED(whichPlot);
    Q_UNUSED(label);

//    switch(whichPlot) {
//        case 1:
//            label = " ";
//            break;
//    }

}


void PhotometryTransformsDialog::SetYAxisLabel(int whichPlot, const char *label) {

    Q_UNUSED(whichPlot);
    Q_UNUSED(label);

//    switch(whichPlot) {
//        case 1:
//            label = " ";
//            break;
//    }
}


void PhotometryTransformsDialog::InitMagvsAMGraphs() {

    int iFilter;
    char buffer[200];

    // Delete any previously defined structures

        // Instr. mag vs airmass

    for (iFilter=0; iFilter<4; iFilter++) {
        MagvsAM[iFilter]->clearGraphs();
    }

    for (iFilter=0; iFilter<4; iFilter++) {
        MagvsAM[iFilter]->addGraph();
        sprintf(buffer,"%c vs Airmass (Data)", filterName[iFilter]);
        MagvsAM[iFilter]->graph(0)->setName(buffer);
        MagvsAM[iFilter]->graph(0)->setPen(QPen(Color[0]));
        MagvsAM[iFilter]->graph(0)->setLineStyle(QCPGraph::lsNone);
        MagvsAM[iFilter]->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
        MagvsAM[iFilter]->addGraph();
        sprintf(buffer,"%c vs Airmass (Fit)", filterName[iFilter]);
        MagvsAM[iFilter]->graph(1)->setName(buffer);
        MagvsAM[iFilter]->graph(1)->setPen(QPen(Color[1]));
        MagvsAM[iFilter]->graph(1)->setLineStyle(QCPGraph::lsLine);
        MagvsAM[iFilter]->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));
        MagvsAM[iFilter]->legend->setVisible(true);
        MagvsAM[iFilter]->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);

        MagvsAM[iFilter]->legend->setFont(QFont("Helvetica",9));
        MagvsAM[iFilter]->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
        MagvsAM[iFilter]->xAxis->ticker()->setTickCount(9);
        MagvsAM[iFilter]->xAxis->setNumberFormat("f");
        MagvsAM[iFilter]->xAxis->setNumberPrecision(3);
        MagvsAM[iFilter]->xAxis->moveRange(-10);
        MagvsAM[iFilter]->axisRect()->setupFullAxesBox();
        MagvsAM[iFilter]->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                    QCP::iSelectLegend | QCP::iSelectPlottables);
        sprintf(buffer, "Instr. %c Mag Airmass", filterName[iFilter]);
        MagvsAMTitle[iFilter] = new QCPTextElement(MagvsAM[iFilter], buffer, QFont("sans", 14, QFont::Bold));
        if (MagvsAM[iFilter]->plotLayout()->rowCount() == 1) {
            MagvsAM[iFilter]->plotLayout()->insertRow(0);
            MagvsAM[iFilter]->plotLayout()->addElement(0, 0, MagvsAMTitle[iFilter]);
        }
        sprintf(buffer, "%c_instr (mags)", filterName[iFilter]);
        MagvsAM[iFilter]->yAxis->setLabel(buffer);
        MagvsAM[iFilter]->xAxis->setLabel("Airmass (unitless)");

        MagvsXErrorBars[iFilter] = new QCPErrorBars(MagvsAM[iFilter]->xAxis, MagvsAM[iFilter]->yAxis);
        MagvsXErrorBars[iFilter]->removeFromLegend();
        MagvsXErrorBars[iFilter]->setAntialiased(false);
        MagvsXErrorBars[iFilter]->setDataPlottable(MagvsAM[iFilter]->graph(0));
        MagvsXErrorBars[iFilter]->setPen(QPen(QColor(180,180,180)));
    }

}


void PhotometryTransformsDialog::InitKvsColorGraphs() {

    int iFilter;
    char buffer[200];

    // Delete any previously defined structures

    for (iFilter=0; iFilter<4; iFilter++) {
        MagKvsColor[iFilter]->clearGraphs();
    }

    for (iFilter=0; iFilter<4; iFilter++) {
        MagKvsColor[iFilter]->addGraph();
        sprintf(buffer,"K_%c (Data)", filterName[iFilter]);
        MagKvsColor[iFilter]->graph(0)->setName(buffer);
        MagKvsColor[iFilter]->graph(0)->setPen(QPen(Color[0]));
        MagKvsColor[iFilter]->graph(0)->setLineStyle(QCPGraph::lsNone);
        MagKvsColor[iFilter]->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
        MagKvsColor[iFilter]->addGraph();
        sprintf(buffer,"K_%c (Fit)", filterName[iFilter]);
        MagKvsColor[iFilter]->graph(1)->setName(buffer);
        MagKvsColor[iFilter]->graph(1)->setPen(QPen(Color[1]));
        MagKvsColor[iFilter]->graph(1)->setLineStyle(QCPGraph::lsLine);
        MagKvsColor[iFilter]->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));
        MagKvsColor[iFilter]->legend->setVisible(true);
        MagKvsColor[iFilter]->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);
        MagKvsColor[iFilter]->legend->setFont(QFont("Helvetica",9));
        MagKvsColor[iFilter]->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
        MagKvsColor[iFilter]->xAxis->ticker()->setTickCount(9);
        MagKvsColor[iFilter]->xAxis->setNumberFormat("f");
        MagKvsColor[iFilter]->xAxis->setNumberPrecision(3);
        MagKvsColor[iFilter]->xAxis->moveRange(-10);
        MagKvsColor[iFilter]->axisRect()->setupFullAxesBox();
        MagKvsColor[iFilter]->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                    QCP::iSelectLegend | QCP::iSelectPlottables);
        sprintf(buffer, "K_%c", filterName[iFilter]);
        MagKvsColorTitle[iFilter] = new QCPTextElement(MagKvsColor[iFilter], buffer, QFont("sans", 14, QFont::Bold));
        if (MagKvsColor[iFilter]->plotLayout()->rowCount() == 1) {
            MagKvsColor[iFilter]->plotLayout()->insertRow(0);
            MagKvsColor[iFilter]->plotLayout()->addElement(0, 0, MagKvsColorTitle[iFilter]);
        }
        sprintf(buffer, "K_%c (mags/AM)", filterName[iFilter]);
        MagKvsColor[iFilter]->yAxis->setLabel(buffer);
        MagKvsColor[iFilter]->xAxis->setLabel("Color(B-V) (mags)");
        MagKvsColorErrorBars[iFilter] = new QCPErrorBars(MagKvsColor[iFilter]->xAxis, MagKvsColor[iFilter]->yAxis);
        MagKvsColorErrorBars[iFilter]->removeFromLegend();
        MagKvsColorErrorBars[iFilter]->setAntialiased(false);
        MagKvsColorErrorBars[iFilter]->setDataPlottable(MagKvsColor[iFilter]->graph(0));
        MagKvsColorErrorBars[iFilter]->setPen(QPen(QColor(180,180,180)));
    }
}


void PhotometryTransformsDialog::InitZeroPointGraphs() {

    int iFilter;
    char buffer[200];

    // Delete any previously defined structures

    for (iFilter=0; iFilter<4; iFilter++) {
        MagZeroPoint[iFilter]->clearGraphs();
    }

    for (iFilter=0; iFilter<4; iFilter++) {

        MagZeroPoint[iFilter]->addGraph();
        sprintf(buffer,"%c Zero Point (Data)", filterName[iFilter]);
        MagZeroPoint[iFilter]->graph(0)->setName(buffer);
        MagZeroPoint[iFilter]->graph(0)->setPen(QPen(Color[0]));
        MagZeroPoint[iFilter]->graph(0)->setLineStyle(QCPGraph::lsNone);
        MagZeroPoint[iFilter]->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
        MagZeroPoint[iFilter]->addGraph();
        sprintf(buffer,"%c Zero Point (Fit)", filterName[iFilter]);
        MagZeroPoint[iFilter]->graph(1)->setName(buffer);
        MagZeroPoint[iFilter]->graph(1)->setPen(QPen(Color[1]));
        MagZeroPoint[iFilter]->graph(1)->setLineStyle(QCPGraph::lsLine);
        MagZeroPoint[iFilter]->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));
        MagZeroPoint[iFilter]->legend->setVisible(true);
        MagZeroPoint[iFilter]->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);
        MagZeroPoint[iFilter]->legend->setFont(QFont("Helvetica",9));
        MagZeroPoint[iFilter]->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
        MagZeroPoint[iFilter]->xAxis->ticker()->setTickCount(9);
        MagZeroPoint[iFilter]->xAxis->setNumberFormat("f");
        MagZeroPoint[iFilter]->xAxis->setNumberPrecision(3);
        MagZeroPoint[iFilter]->xAxis->moveRange(-10);
        MagZeroPoint[iFilter]->axisRect()->setupFullAxesBox();
        MagZeroPoint[iFilter]->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                    QCP::iSelectLegend | QCP::iSelectPlottables);
        sprintf(buffer, "%c Zero Point", filterName[iFilter]);
        MagZeroPointTitle[iFilter] = new QCPTextElement(MagZeroPoint[iFilter], buffer, QFont("sans", 14, QFont::Bold));
        if (MagZeroPoint[iFilter]->plotLayout()->rowCount() == 1) {
            MagZeroPoint[iFilter]->plotLayout()->insertRow(0);
            MagZeroPoint[iFilter]->plotLayout()->addElement(0, 0, MagZeroPointTitle[iFilter]);
        }
        sprintf(buffer, "%c Zero Point (mags) ", filterName[iFilter]);
        MagZeroPoint[iFilter]->yAxis->setLabel(buffer);
        MagZeroPoint[iFilter]->xAxis->setLabel("Color(B-V) (mags)");
        MagZeroPointErrorBars[iFilter] = new QCPErrorBars(MagZeroPoint[iFilter]->xAxis, MagZeroPoint[iFilter]->yAxis);
        MagZeroPointErrorBars[iFilter]->removeFromLegend();
        MagZeroPointErrorBars[iFilter]->setAntialiased(false);
        MagZeroPointErrorBars[iFilter]->setDataPlottable(MagZeroPoint[iFilter]->graph(0));
        MagZeroPointErrorBars[iFilter]->setPen(QPen(QColor(180,180,180)));
    }
}

void PhotometryTransformsDialog::InitColorTransformGraphs() {

    ui->ColorTransformCustomPlot->clearGraphs();
    ui->ColorTransformResidCustomPlot->clearGraphs();

    ui->ColorTransformCustomPlot->addGraph();
    ui->ColorTransformCustomPlot->graph(0)->setName("Color Transform (Data)");
    ui->ColorTransformCustomPlot->graph(0)->setPen(QPen(Color[0]));
    ui->ColorTransformCustomPlot->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->ColorTransformCustomPlot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->ColorTransformCustomPlot->addGraph();
    ui->ColorTransformCustomPlot->graph(1)->setName("Color Transform (Fit)");
    ui->ColorTransformCustomPlot->graph(1)->setPen(QPen(Color[1]));
    ui->ColorTransformCustomPlot->graph(1)->setLineStyle(QCPGraph::lsLine);
    ui->ColorTransformCustomPlot->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));
    ui->ColorTransformResidCustomPlot->addGraph();
    ui->ColorTransformResidCustomPlot->graph(0)->setName("Color Transform Residuals (Data)");
    ui->ColorTransformResidCustomPlot->graph(0)->setPen(QPen(Color[0]));
    ui->ColorTransformResidCustomPlot->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->ColorTransformResidCustomPlot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->ColorTransformCustomPlot->legend->setVisible(true);
    ui->ColorTransformCustomPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);
    ui->ColorTransformCustomPlot->legend->setFont(QFont("Helvetica",9));
    ui->ColorTransformCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->ColorTransformCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->ColorTransformCustomPlot->xAxis->setNumberFormat("f");
    ui->ColorTransformCustomPlot->xAxis->setNumberPrecision(3);
    ui->ColorTransformCustomPlot->xAxis->moveRange(-10);
    ui->ColorTransformCustomPlot->axisRect()->setupFullAxesBox();
    ui->ColorTransformCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);
    ColorTransformTitle = new QCPTextElement(ui->ColorTransformCustomPlot, "Color Transform", QFont("sans", 14, QFont::Bold));
    if (ui->ColorTransformCustomPlot->plotLayout()->rowCount() == 1) {
        ui->ColorTransformCustomPlot->plotLayout()->insertRow(0);
        ui->ColorTransformCustomPlot->plotLayout()->addElement(0, 0, ColorTransformTitle);
    }
    ui->ColorTransformCustomPlot->yAxis->setLabel("Instrumental Color(b-v) (mags");
    ui->ColorTransformCustomPlot->xAxis->setLabel("Standard Color(B-V) (mags)");

    ui->ColorTransformResidCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->ColorTransformResidCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->ColorTransformResidCustomPlot->xAxis->setNumberFormat("f");
    ui->ColorTransformResidCustomPlot->xAxis->setNumberPrecision(3);
    ui->ColorTransformResidCustomPlot->xAxis->moveRange(-10);
    ui->ColorTransformResidCustomPlot->axisRect()->setupFullAxesBox();
    ui->ColorTransformResidCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);
    ColorTransformResidTitle = new QCPTextElement(ui->ColorTransformResidCustomPlot, "Color Transform Residuals", QFont("sans", 14, QFont::Bold));
    if (ui->ColorTransformResidCustomPlot->plotLayout()->rowCount() == 1) {
        ui->ColorTransformResidCustomPlot->plotLayout()->insertRow(0);
        ui->ColorTransformResidCustomPlot->plotLayout()->addElement(0, 0, ColorTransformResidTitle);
    }
    ui->ColorTransformResidCustomPlot->yAxis->setLabel("Color Transform Residual (mags)");
    ui->ColorTransformResidCustomPlot->xAxis->setLabel("Standard Color(B-V) (mags)");

    ColorTransformErrorBars = new QCPErrorBars(ui->ColorTransformCustomPlot->xAxis, ui->ColorTransformCustomPlot->yAxis);
    ColorTransformErrorBars->removeFromLegend();
    ColorTransformErrorBars->setAntialiased(false);
    ColorTransformErrorBars->setDataPlottable(ui->ColorTransformCustomPlot->graph(0));
    ColorTransformErrorBars->setPen(QPen(QColor(180,180,180)));

    ColorTransformResidErrorBars = new QCPErrorBars(ui->ColorTransformResidCustomPlot->xAxis, ui->ColorTransformResidCustomPlot->yAxis);
    ColorTransformResidErrorBars->removeFromLegend();
    ColorTransformResidErrorBars->setAntialiased(false);
    ColorTransformResidErrorBars->setDataPlottable(ui->ColorTransformResidCustomPlot->graph(0));
    ColorTransformResidErrorBars->setPen(QPen(QColor(180,180,180)));
}


void PhotometryTransformsDialog::InitCorrectedMagResidGraphs() {

    int iFilter;
    char buffer[200];

    // Delete any previously defined structures

    for (iFilter=0; iFilter<4; iFilter++) {
        CorrectedMagResid[iFilter]->clearGraphs();
    }

    for (iFilter=0; iFilter<4; iFilter++) {

        CorrectedMagResid[iFilter]->addGraph();
        sprintf(buffer,"%c Corrected Mag Residuals", filterName[iFilter]);
        CorrectedMagResid[iFilter]->graph(0)->setName(buffer);
        CorrectedMagResid[iFilter]->graph(0)->setPen(QPen(Color[0]));
        CorrectedMagResid[iFilter]->graph(0)->setLineStyle(QCPGraph::lsNone);
        CorrectedMagResid[iFilter]->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
        CorrectedMagResid[iFilter]->legend->setVisible(true);
        CorrectedMagResid[iFilter]->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);
        CorrectedMagResid[iFilter]->legend->setFont(QFont("Helvetica",9));
        CorrectedMagResid[iFilter]->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
        CorrectedMagResid[iFilter]->xAxis->ticker()->setTickCount(9);
        CorrectedMagResid[iFilter]->xAxis->setNumberFormat("f");
        CorrectedMagResid[iFilter]->xAxis->setNumberPrecision(3);
        CorrectedMagResid[iFilter]->xAxis->moveRange(-10);
        CorrectedMagResid[iFilter]->axisRect()->setupFullAxesBox();
        CorrectedMagResid[iFilter]->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                    QCP::iSelectLegend | QCP::iSelectPlottables);
        sprintf(buffer, "%c Residuals", filterName[iFilter]);
        CorrectedMagResidTitle[iFilter] = new QCPTextElement(CorrectedMagResid[iFilter], buffer, QFont("sans", 14, QFont::Bold));
        if (CorrectedMagResid[iFilter]->plotLayout()->rowCount() == 1) {
            CorrectedMagResid[iFilter]->plotLayout()->insertRow(0);
            CorrectedMagResid[iFilter]->plotLayout()->addElement(0, 0, CorrectedMagResidTitle[iFilter]);
        }
        sprintf(buffer, "%c Residuals (mags) ", filterName[iFilter]);
        CorrectedMagResid[iFilter]->yAxis->setLabel(buffer);
        CorrectedMagResid[iFilter]->xAxis->setLabel("Color(B-V) (mags)");
        CorrectedMagResidErrorBars[iFilter] = new QCPErrorBars(CorrectedMagResid[iFilter]->xAxis, CorrectedMagResid[iFilter]->yAxis);
        CorrectedMagResidErrorBars[iFilter]->removeFromLegend();
        CorrectedMagResidErrorBars[iFilter]->setAntialiased(false);
        CorrectedMagResidErrorBars[iFilter]->setDataPlottable(CorrectedMagResid[iFilter]->graph(0));
        CorrectedMagResidErrorBars[iFilter]->setPen(QPen(QColor(180,180,180)));
    }
}


void PhotometryTransformsDialog::InitGraphs() {

    InitMagvsAMGraphs();

    InitKvsColorGraphs();

    InitColorTransformGraphs();

    InitZeroPointGraphs();

    InitCorrectedMagResidGraphs();

}

void PhotometryTransformsDialog::on_SaveButton_clicked() {

    FILE *fptr;
    char dir[300], *FileName, Message[300], Prompt[300];
    QByteArray ba;
    QString fileName;
    bool OkayToWrite;

    // Prompt for file name

    QFileDialog dialog(this, "Save Transform Coefficients File");
    strncpy(dir, DEFAULT_IMAGE_DIRECTORY, sizeof(dir));
    strncat(dir, "/Transforms.trn", sizeof(dir)-strlen(dir)-1);

    OkayToWrite = false;
    do {
        fileName = QFileDialog::getSaveFileName(this, "Save Transform Coefficents File", dir, "Transforms (*.trn)");
        ba = fileName.toLocal8Bit();
        FileName = ba.data();

        if (fileName == nullptr)
            return;

       fptr = fopen(FileName, "r");

        // If file exist ask if user wants to overwrite

       if (fptr != nullptr) {
            fclose(fptr);
            sprintf(Prompt, "File %s exists, overwrite it?", FileName);
            int ret = MessageBox(Prompt, YESNO, false);
            switch (ret) {
                case CANCEL:  // do nothing & return
                    return;
                case YES: // overwrite file
                    remove(FileName);
                    OkayToWrite = true;
                    break;
                case NO: // display save file dialog again
                    break;
            }
       } else {
           OkayToWrite = true;
       }
    } while (! OkayToWrite);

    fptr = fopen(FileName, "w");
    if (fptr == nullptr) {
        sprintf(Message, "*** Fatal - Can't open transform file %s for writing", FileName);
        mainWindow->StatusPrint(Message);
        return;
    }

    fprintf(fptr, "%s", TRANSFORM_AIRMASS_COEFF_HEADER);
    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
        fprintf(fptr, "Filter: %c, Valid: %d, K: %7.3f +/- %7.3f, K':%7.3f +/- %7.3f\n", filterName[i],
            airMassCoeffs.Valid[i], airMassCoeffs.K[i], airMassCoeffs.KErr[i],
            airMassCoeffs.Kp[i], airMassCoeffs.KpErr[i]);
    }
    fprintf(fptr, "Transform Coefficients:\n");
    for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
        fprintf(fptr, "Filter: %c, Valid: %d, TColor: %7.3f +/- %7.3f, ZColor: %7.3f +/- %7.3f, ZPColor: %7.3f +/- %7.3f,"
            " ZP: %7.3f +/- %7.3f\n", filterName[i], transCoeff.valid[i],
            transCoeff.TColor, transCoeff.TColorErr,
            transCoeff.ZColor, transCoeff.ZColorErr,
            transCoeff.ZPColor[i], transCoeff.ZPColorErr[i],
            transCoeff.ZP[i], transCoeff.ZPErr[i]);
    }
    fflush(fptr);
    fclose(fptr);
    sprintf(Message, "*** Info - Saved transforms to file %s\n", FileName);
    mainWindow->StatusPrint(Message);

}


void PhotometryTransformsDialog::on_ComputeButton_clicked() {

    INSTRUMENTSTAR *isPtr;
    STANDARDSTAR *ssPtr;
    int nNotMatched, nMatched, nPts[MAXNUMPHOTFILTERS];
    char Message[200], buffer[80];
    double x, y, yErr, magErr, stdMagErr, sumSq[MAXNUMPHOTFILTERS], rms[MAXNUMPHOTFILTERS];

    // Match instrument stars to standard stars

    nNotMatched = nMatched = 0;
    isPtr = instrumentStarHead;
    while (isPtr != nullptr) {
        isPtr->matchPtr = nullptr;
        ssPtr = mainWindow->standardStarHead;
        while (ssPtr != nullptr) {
            if (strncmp(isPtr->AUID, ssPtr->AUID, sizeof(ssPtr->AUID)) == 0) {
                isPtr->matchPtr = ssPtr;
                break;
            }
            ssPtr = ssPtr->next;
        }
        if (isPtr->matchPtr != nullptr) {
            isPtr->Use = true;
            nMatched++;
        } else {
            sprintf(Message, "*** Warning - Instrument star at (%lf,%lf) not matched to standard star. (on_ComputeButton_clicked)", isPtr->ra, isPtr->dec);
            mainWindow->StatusPrint(Message);
            isPtr->Use = false;
            nNotMatched++;
        }
        isPtr = isPtr->next;
    }
    sprintf(Message, "*** Info - %d instrument stars were matched, %d were not matched (on_ComputeButton_clicked)", nMatched, nNotMatched);
    mainWindow->StatusPrint(Message);

    // Init graphs

//    InitGraphs();

    // Compute airmass and zeropoint coefficients

    ComputeAirMassCoeff(USE_STANDARD_STARS, instrumentStarHead);

    // Computer Zero Airmass Mags

    ComputeZeroAirmassMags(instrumentStarHead, &airMassCoeffs);

    // Compute color transforms coefficients

    ComputeColorTransforms();

    // Compute corrected magnitude residuals as a check on transforms

    InitCorrectedMagResidGraphs();
    TransformToStandard(instrumentStarHead, &airMassCoeffs, &transCoeff);

    isPtr = instrumentStarHead;
    for (int iFilter=0; iFilter<MAXNUMPHOTFILTERS; iFilter++) {
        sumSq[iFilter] = 0.0;
        nPts[iFilter] = 0;
    }
    while (isPtr != nullptr) {
        if ((isPtr->matchPtr != nullptr) && isPtr->Use) {
            for (int iFilter=0; iFilter<MAXNUMPHOTFILTERS; iFilter++) {
                x = isPtr->matchPtr->mags[0] - isPtr->matchPtr->mags[1];     // Color = B-V
                y = isPtr->correctedMag[iFilter] - isPtr->matchPtr->mags[iFilter];
                sumSq[iFilter] += y*y;
                nPts[iFilter]++;
                magErr = isPtr->correctedMagErr[iFilter];
                stdMagErr = isPtr->matchPtr->magErrs[iFilter];
                yErr = sqrt(magErr*magErr + stdMagErr*stdMagErr);
                CorrectedMagResid[iFilter]->graph(0)->addData(x, y);
                CorrectedMagResidErrorBars[iFilter]->addData(yErr);
            }
        }
        isPtr = isPtr->next;
    }

    for (int iFilter=0; iFilter<MAXNUMPHOTFILTERS; iFilter++) {
        CorrectedMagResid[iFilter]->rescaleAxes();
        CorrectedMagResid[iFilter]->replot();
        if (nPts[iFilter] > 0) {
            rms[iFilter] = sqrt(sumSq[iFilter]/nPts[iFilter]);
            sprintf(buffer, "RMS: %lf", rms[iFilter]);
            switch (iFilter) {
                case 0: // B
                    ui->BRMSLabel->setText(buffer);
                    break;
                case 1: // V
                    ui->VRMSLabel->setText(buffer);
                    break;
                case 2: // R
                    ui->RRMSLabel->setText(buffer);
                    break;
                case 3: // I
                    ui->IRMSLabel->setText(buffer);
                    break;
            }
        }
    }

    ui->CalibrationTabWidget->setCurrentIndex(4);
}


void PhotometryTransformsDialog::ComputeColorTransforms() {

    double TColor, TColorErr, ZColor, ZColorErr, xx, yy, rms, sumchisq, sumchisqReduced;
    double x[MAXNUMPHOTMAGS], y[MAXNUMPHOTMAGS], yErr[MAXNUMPHOTMAGS], yWgts[MAXNUMPHOTMAGS], chi[MAXNUMPHOTMAGS];
    double chiSq, xmin, xmax, step, ymin, ymax;
    double ZPColor, ZPColorErr, ZP, ZPErr, delX, delY, cov01, color;
    int npts, i, j;
    INSTRUMENTSTAR *sptr;
    char buffer[160], Message[200];

    // Check if we have standard stars in list

    if (mainWindow->standardStarHead == nullptr) {
        mainWindow->StatusPrint("*** Warning - Standard star list is empty. Load ref. stars and photometry, then do airmass\n");
        return;
    }

    // Check if airmass coefficents have been computed

    if ((! airMassCoeffs.Valid[0]) || (! airMassCoeffs.Valid[1])) {
        mainWindow->StatusPrint("*** Warning - Must have airmass coefficients for at least B & V filters first. Do airmass\n");
        return;
    }

    // Compute color transforms:  B-V = TColor * (b-v) + ZColor

    ui->CalibrationTabWidget->setCurrentIndex(2);

    FinishedButtonClicked = false;
    DeletePointButtonClicked = false;

    do {  // Loop to edit graphs (FinishButtonClicked)

        InitColorTransformGraphs();
        sptr = instrumentStarHead;
        npts = 0;
        xmin = 999.0;  xmax = -999.0;
        ymin = 999.0;  ymax = -999.0;
        while (sptr != NULL) {
            if ((sptr->zeroAMMag[0] < 900.0) && (sptr->zeroAMMag[1] < 900.0) && sptr->Use) {
               if (sptr->matchPtr == nullptr) {
                    sptr = sptr->next;
                    continue;
                }
                x[npts] = (sptr->matchPtr->mags[0]-sptr->matchPtr->mags[1]);
                if (x[npts] > xmax) xmax = x[npts];
                if (x[npts] < xmin) xmin = x[npts];
                y[npts] = sptr->zeroAMMag[0] - sptr->zeroAMMag[1];
                if (y[npts] < ymin) ymin = y[npts];
                if (y[npts] > ymax) ymax = y[npts];
                yErr[npts] = sqrt(sptr->zeroAMMagErr[0]*sptr->zeroAMMagErr[0] +
                                  sptr->zeroAMMagErr[1]*sptr->zeroAMMagErr[1]);
                if (yErr[npts] < 0.001) yErr[npts] = 0.001;
                yWgts[npts] = 1.0/yErr[npts];
                AddDataPointData(8, x[npts], y[npts], yErr[npts]);
                npts++;
                if (npts > MAXNUMPHOTMAGS) {
                    sprintf(Message, "*** Warning - Truncated color plot to %d points", MAXNUMPHOTMAGS);
                    mainWindow->StatusPrint(Message);
                    break;
                }
            }
            sptr = sptr->next;
        }

        // Fit data to linear function if enough points

        if (npts >= 2) {
            int result = gsl_fit_wlinear(x, 1, yWgts, 1, y, 1, npts, &ZColor, &TColor, &ZColorErr, &cov01, &TColorErr, &chiSq);
            if (result != 0) {
                sprintf(Message, "*** Info - gsl_fit_wlinear returned %d (on_ComputeButton_clicked)", result);
                mainWindow->StatusPrint(Message);
            }

            // save results & report

            transCoeff.TColor = 1.0/TColor;
            transCoeff.TColorErr = TColorErr/(TColor*TColor);
            transCoeff.ZColor = -ZColor/TColor;
            transCoeff.ZColorErr = sqrt((ZColor*ZColor/pow(TColor,4.0))*TColorErr*TColorErr +
                                         ZColorErr*ZColorErr/(TColor*TColor));
            sprintf(Message, "*** Info - Color transforms: T = %7.4f +/- %7.4f Z = %7.4f +/- %7.4f\n",
                    transCoeff.TColor, transCoeff.TColorErr, transCoeff.ZColor, transCoeff.ZColorErr);
            mainWindow->StatusPrint(Message);

            // Add fitted curve to plot

            step = (xmax - xmin)/100.0;
            for (i=0; i<100; i++) {
                xx = i*step + xmin;
                yy = TColor*xx + ZColor;
                AddDataPointFit(8, xx, yy);
            }

            // Compute residuals

            ymin = 999.0;  ymax = -999.0;
            sumchisq = 0.0;
            for (i=0; i<npts; i++) {
                chi[i] = (y[i] - (TColor*x[i] + ZColor))/yErr[i];
                AddDataPointData(9, x[i], chi[i]*yErr[i], yErr[i]);
                sumchisq += chi[i]*chi[i];
                if (chi[i]*yErr[i] < ymin) ymin = chi[i]*yErr[i];
                if (chi[i]*yErr[i] > ymax) ymax = chi[i]*yErr[i];
            }
            AddDataPointData(-8, 0.0, 0.0, 0.0);
            rms = sqrt(sumchisq/(npts-1));
            transCoeff.ColorRMS = rms;
            transCoeff.ColorChiSq = sumchisq;
            SetColorFitTLabel(TColor, TColorErr);
            SetColorFitZLabel(ZColor, ZColorErr);
            SetColorChiSqDOFLabel(sumchisq, npts-2);

            // Wait for user to click either finished button or delete a point button

            while ((! FinishedButtonClicked) && (! DeletePointButtonClicked))
                usleep(200000);

            if (DeletePointButtonClicked) {
                if (WhichGraphActive != 0) {
                    mainWindow->StatusPrint("*** Info - To delete a point, must left-click on point first, then click Delete Point button");
                } else {
                    delX = ColorTransformXClicked;
                    delY = ColorTransformYClicked;
                    sptr = instrumentStarHead;
                    while (sptr != NULL) {
                        double color = sptr->matchPtr->mags[0]-sptr->matchPtr->mags[1];
                        if ((fabs(color-delX) < 0.05) &&
                            (fabs((sptr->zeroAMMag[0]-sptr->zeroAMMag[1])-delY) < 0.05) && sptr->Use) {
                            sptr->Use = false;
                            sprintf(Message, "*** Info - Removing star %s, (%lf,%lf)", sptr->AUID, color, sptr->zeroAMMag[0]-sptr->zeroAMMag[1]);
                            mainWindow->StatusPrint(Message);
                            break;
                        }
                        sptr = sptr->next;
                    }
                }
                DeletePointButtonClicked = false;
                WhichGraphActive = -1;
            }
        }
    } while (! FinishedButtonClicked);

   // Compute B, V, R, & I zero points

    ui->CalibrationTabWidget->setCurrentIndex(3);
    DeletePointButtonClicked = FinishedButtonClicked = false;

    do { // edit fits loop

        InitZeroPointGraphs();
        for (i=0; i<4; i++) { // loop over filters
            transCoeff.valid[i] = false;
            npts = 0;
            xmin = ymin = 999.0;
            xmax = ymax = -999.0;
            sptr = instrumentStarHead;
            while (sptr != NULL) {
                if (sptr->matchPtr == nullptr) {
                    sptr = sptr->next;
                    continue;
                }
                if ((sptr->zeroAMMag[i] < 900.0) && sptr->Use) {
                    color = sptr->matchPtr->mags[0] - sptr->matchPtr->mags[1];
                    x[npts]  = color;
                    y[npts] = (sptr->matchPtr->mags[i] - sptr->zeroAMMag[i]);
                    yErr[npts] = sqrt(sptr->matchPtr->magErrs[i]*sptr->matchPtr->magErrs[i] +
                        sptr->zeroAMMagErr[i]*sptr->zeroAMMagErr[i]);
                    if (yErr[npts] < 0.01) {
                        yErr[npts] = 0.01;
                    }
                    yWgts[npts] = 1.0/yErr[npts];
                    AddDataPointData(i+10, x[npts], y[npts], yErr[npts]);
                    if (x[npts] < xmin) xmin = x[npts];
                    if (x[npts] > xmax) xmax = x[npts];
                    if (y[npts] < ymin) ymin = y[npts];
                    if (y[npts] > ymax) ymax = y[npts];
                    npts++;
                }
                sptr = sptr->next;
            }
            if (npts < 3) {
                transCoeff.valid[i] = false;
                continue;
            }
            int result = gsl_fit_wlinear(x, 1, yWgts, 1, y, 1, npts, &ZP, &ZPColor, &ZPErr, &cov01, &ZPColorErr, &chiSq);
            if (result != 0) {
                sprintf(Message, "*** Info - gsl_fit_wlinear returned %d (on_ComputeButton_clicked)", result);
                mainWindow->StatusPrint(Message);
            }
            if (fabs(ZPColor/ZPColorErr) < 1.0) {
                transCoeff.ZPColor[i] = 0.0;
                transCoeff.ZPColorErr[i] = ZPColorErr;
                transCoeff.ZP[i] = ZP;
                transCoeff.ZPErr[i] = ZPErr;
            } else {
                //transCoeffs.ZPColor[i] = (float) (1.0/ZPColor);
                //transCoeffs.ZPColorErr[i] = ZPColorErr/(ZPColor*ZPColor);
                //transCoeffs.ZP[i] = -ZP/ZPColor;
                //transCoeffs.ZPErr[i] = (float) Math::Sqrt((ZP*ZP/Math::Pow(ZPColor,4.0))*ZPColorErr*ZPColorErr +
                   // ZPErr*ZPErr/(ZPColor*ZPColor));
                transCoeff.ZPColor[i] = ZPColor;
                transCoeff.ZPColorErr[i] = ZPColorErr;
                transCoeff.ZP[i] = ZP;
                transCoeff.ZPErr[i] = ZPErr;
                transCoeff.valid[i] = true;
            }
            sprintf(Message, "*** Info - Zero point (%c);  ZP color term = %7.4lf +/- %7.4lf "
                             "ZP = %7.4lf +/- %7.4lf\n",
                             filterName[i], transCoeff.ZPColor[i], transCoeff.ZPColorErr[i],
                             transCoeff.ZP[i], transCoeff.ZPErr[i]);
            mainWindow->StatusPrint(buffer);

            // Add fit curve points to graph

            step = ((xmax - xmin)/100.0);
            for (j=0; j<100; j++) {
                xx = j*step + xmin;
                yy = ZPColor*xx + ZP;
                AddDataPointFit(i+10, xx, yy);
            }
            AddDataPointData(-10, 0.0, 0.0, 0.0);
            sumchisq = sumchisqReduced = 0.0;
            for (j=0; j<npts; j++) {
                chi[j] = y[j] - (ZP + ZPColor*x[j]);
                sumchisq += chi[j]*chi[j];
                sumchisqReduced += chi[j]*chi[j]/(yErr[j]*yErr[j]);
            }
            rms = sqrt(sumchisq/(npts-1));
            transCoeff.RMS[i] = rms;
            transCoeff.ChiSq[i] = sumchisqReduced;
            SetFitZPColorLabel(i, transCoeff.ZPColor[i], transCoeff.ZPColorErr[i]);
            SetFitZPLabel(i, transCoeff.ZP[i], transCoeff.ZPErr[i]);
            SetFitZPChiSqLabel(i, sumchisqReduced, npts-2);

        } // end of filter loop

        WhichGraphActive = -1;
        while ((! FinishedButtonClicked) && (! DeletePointButtonClicked))
            usleep(200000);  // Wait for user button

        if (DeletePointButtonClicked) {
            if (WhichGraphActive < 0) {
                mainWindow->StatusPrint("*** Info - To delete a point, must left-click on point first, then click Delete Point button");
            } else {
                delX = BZeroPointXClicked;
                delY = BZeroPointYClicked;
                sptr = instrumentStarHead;
                while (sptr != nullptr) {
                    double color = sptr->matchPtr->mags[0] - sptr->matchPtr->mags[1];
                    if ((fabs(color-delX) < 0.05) &&
                            (fabs((sptr->matchPtr->mags[WhichGraphActive]-sptr->zeroAMMag[WhichGraphActive])-delY) < 0.05)) {
                        sptr->Use = false;
                        break;
                    }
                    sptr = sptr->next;
                }
            }
            DeletePointButtonClicked = false;
            WhichGraphActive = -1;
        }
    } while (! FinishedButtonClicked);

}


bool PhotometryTransformsDialog::CollectPhotometry(PHOTOMETRYPOINT *pPtr, PHOTOMETRYSET *photSet) {

    double magErrCut[MAXNUMPHOTFILTERS];
    int nPhots[MAXNUMPHOTFILTERS];

    // Get mag error cuts from UI

    magErrCut[0] = ui->MagErrCutSpinBox->value();
    magErrCut[1] = magErrCut[2] = magErrCut[3] = magErrCut[0];

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) nPhots[i] = 0;

    // Loop over photometry for this star

    while (pPtr != nullptr) {  // phot loop
        switch(pPtr->filter) {
            case 'B':
                if (pPtr->magErr <= magErrCut[0]) {
                    photSet->mags[0][nPhots[0]] = pPtr->mag;
                    photSet->magErrs[0][nPhots[0]] = pPtr->magErr;
                    photSet->airMass[0][nPhots[0]] = pPtr->airMass;
                    photSet->doFit[0][nPhots[0]++] &= true;
            }
            break;
        case 'V':
            if (pPtr->magErr <= magErrCut[1]) {
                photSet->mags[1][nPhots[1]] = pPtr->mag;
                photSet->magErrs[1][nPhots[1]] = pPtr->magErr;
                photSet->airMass[1][nPhots[1]] = pPtr->airMass;
                photSet->doFit[1][nPhots[1]++] &= true;
            }
            break;
        case 'R':
            if (pPtr->magErr <= magErrCut[2]) {
                photSet->mags[2][nPhots[2]] = pPtr->mag;
                photSet->magErrs[2][nPhots[2]] = pPtr->magErr;
                photSet->airMass[2][nPhots[2]] = pPtr->airMass;
                photSet->doFit[2][nPhots[2]++] &= true;
            }
            break;
        case 'I':
            if (pPtr->magErr <= magErrCut[3]) {
                photSet->mags[3][nPhots[3]] = pPtr->mag;
                photSet->magErrs[3][nPhots[3]] = pPtr->magErr;
                photSet->airMass[3][nPhots[3]] = pPtr->airMass;
                photSet->doFit[3][nPhots[3]++] &= true;
            }
            break;
        }  // switch
        pPtr = pPtr->next;
    } // phot loop

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) photSet->nPhots[i] = nPhots[i];

    return true;
}

bool PhotometryTransformsDialog::FitAirMassCoefficientsDiff(DIFFSTAR *sPtr, PHOTOMETRYSET *photSet) {

    double fitMags[MAXNUMPHOTMAGS], fitMagWgts[MAXNUMPHOTMAGS], fitAirs[MAXNUMPHOTMAGS];
    double xmin, xmax, ymin, ymax, cov01;
    double b[MAXNUMPHOTFILTERS], bErr[MAXNUMPHOTFILTERS],  K[MAXNUMPHOTFILTERS], KErr[MAXNUMPHOTFILTERS], chiSq[MAXNUMPHOTFILTERS];
    char Message[200];

    if (photSet == nullptr) {
        return false;
    }

    if (!sPtr->Use)
        return false;

    // Loop over filters (b,v,r,i)

    for (int i=0; i<4; i++) {
        int npts = 0;

        // put mags and airmasses into fitting arrays

        xmin = ymin = 999.0;  xmax = ymax = -999.0;
        for (int j=0; j<photSet->nPhots[i]; j++) {
            if (photSet->doFit[i][j]) {
                fitMags[npts] = photSet->mags[i][j];
                fitMagWgts[npts] = 1.0/photSet->magErrs[i][j];
                fitAirs[npts++] = photSet->airMass[i][j];
                if (photSet->airMass[i][j] < xmin) xmin = photSet->airMass[i][j];
                if (photSet->airMass[i][j] > xmax) xmax = photSet->airMass[i][j];
                if (photSet->mags[i][j] < ymin) ymin = photSet->mags[i][j];
                if (photSet->mags[i][j] > ymax) ymax = photSet->mags[i][j];
            }
        }

        // If have at least two points, fit to straight line

        if (npts >= 2) {
            int result = gsl_fit_wlinear(fitAirs, 1, fitMagWgts, 1, fitMags, 1, npts, &b[i], &K[i], &bErr[i], &cov01, &KErr[i], &chiSq[i]);
            if (result != 0) {
                sprintf(Message, "*** Info - gsl_fit_wlinear returned %d (on_ComputeButton_clicked)", result);
                mainWindow->StatusPrint(Message);
            }
            if (npts == 2) {
                sprintf(Message, "*** Warning - only had 2 pts, so error on K & b undefined, estimating from mag errors (%s, %c)", sPtr->AUID, filterName[i]);
                mainWindow->StatusPrint(Message);
                KErr[i] = (photSet->mags[i][0]/photSet->magErrs[i][0] + photSet->mags[i][1]/photSet->magErrs[i][1])/2.0 * K[i];
            }
            for (int j=0; j<photSet->nPhots[i]; j++) {
                if (photSet->doFit[i][j]) {
                    AddDataPointData(i, photSet->airMass[i][j], photSet->mags[i][j], photSet->magErrs[i][j]);
                }
            }
            double step = (float) ((xmax-xmin)/100.); // Plot fit results for user
            for (int j=0; j<100; j++) {
                double xx = xmin + j*step;
                double yy = K[i]*xx + b[i];
                AddDataPointFit(i, xx, yy);
            }

            int nDOF = 0;
            double sumChiSq = 0.0;
            for (int j=0; j<photSet->nPhots[i]; j++) {
                if (photSet->doFit[i][j]) {
                    double reducedChi = (photSet->mags[i][j] - (K[i]*photSet->airMass[i][j] + b[i]))/photSet->magErrs[i][j];
                    sumChiSq += reducedChi*reducedChi;
                    nDOF++;
                }
            }
            nDOF -= 2;  // 2 parms fits
            //                    if (nDOF > 0) {
            //                        chiSq[i] = sumChiSq / nDOF;
            //                    }
            chiSq[i] = sumChiSq;
            SetFitK(i, K[i], KErr[i]);
            SetFitb(i, b[i], bErr[i]);
            SetChiSqDOF(i, chiSq[i], nDOF);
            sPtr->KVals[i] = K[i];
            sPtr->KValErrs[i] = KErr[i];
            sPtr->KValsChiSq[i] = sumChiSq;
            sPtr->KValsDOF[i] = nDOF;
        } else {
            sPtr->Use = false; // signal that don't have a fit for this filter for this star
        }
        sprintf(Message, "Instr. %c Mag Airmass (%s)", filterName[i], sPtr->AUID);
        MagvsAMTitle[i]->setText(Message);

    } // filter loop

    AddDataPointData(-1, 0.0, 0.0, 0.0);  // update Mag vs AM graphs

    return true;
}


bool PhotometryTransformsDialog::FitAirMassCoefficients(INSTRUMENTSTAR *sPtr, PHOTOMETRYSET *photSet) {

    double fitMags[MAXNUMPHOTMAGS], fitMagWgts[MAXNUMPHOTMAGS], fitAirs[MAXNUMPHOTMAGS];
    double xmin, xmax, ymin, ymax, cov01;
    double b[MAXNUMPHOTFILTERS], bErr[MAXNUMPHOTFILTERS],  K[MAXNUMPHOTFILTERS], KErr[MAXNUMPHOTFILTERS], chiSq[MAXNUMPHOTFILTERS];
    char Message[200];

    if (photSet == nullptr) {
        return false;
    }

    if (!sPtr->Use)
        return false;

    // Loop over filters (b,v,r,i)

    for (int i=0; i<4; i++) {
        int npts = 0;

        // put mags and airmasses into fitting arrays

        xmin = ymin = 999.0;  xmax = ymax = -999.0;
        for (int j=0; j<photSet->nPhots[i]; j++) {
            if (photSet->doFit[i][j]) {
                fitMags[npts] = photSet->mags[i][j];
                fitMagWgts[npts] = 1.0/photSet->magErrs[i][j];
                fitAirs[npts++] = photSet->airMass[i][j];
                if (photSet->airMass[i][j] < xmin) xmin = photSet->airMass[i][j];
                if (photSet->airMass[i][j] > xmax) xmax = photSet->airMass[i][j];
                if (photSet->mags[i][j] < ymin) ymin = photSet->mags[i][j];
                if (photSet->mags[i][j] > ymax) ymax = photSet->mags[i][j];
            }
        }

        // If have at least two points, fit to straight line

        if (npts >= 2) {
            int result = gsl_fit_wlinear(fitAirs, 1, fitMagWgts, 1, fitMags, 1, npts, &b[i], &K[i], &bErr[i], &cov01, &KErr[i], &chiSq[i]);
            if (result != 0) {
                sprintf(Message, "*** Info - gsl_fit_wlinear returned %d (on_ComputeButton_clicked)", result);
                mainWindow->StatusPrint(Message);
            }
            if (npts == 2) {
                sprintf(Message, "*** Warning - only had 2 pts, so error on K & b undefined, estimating from mag errors (%s, %c)", sPtr->AUID, filterName[i]);
                mainWindow->StatusPrint(Message);
                KErr[i] = (photSet->mags[i][0]/photSet->magErrs[i][0] + photSet->mags[i][1]/photSet->magErrs[i][1])/2.0 * K[i];
            }
            for (int j=0; j<photSet->nPhots[i]; j++) {
                if (photSet->doFit[i][j]) {
                    AddDataPointData(i, photSet->airMass[i][j], photSet->mags[i][j], photSet->magErrs[i][j]);
                }
            }
            double step = (float) ((xmax-xmin)/100.); // Plot fit results for user
            for (int j=0; j<100; j++) {
                double xx = xmin + j*step;
                double yy = K[i]*xx + b[i];
                AddDataPointFit(i, xx, yy);
            }

            int nDOF = 0;
            double sumChiSq = 0.0;
            for (int j=0; j<photSet->nPhots[i]; j++) {
                if (photSet->doFit[i][j]) {
                    double reducedChi = (photSet->mags[i][j] - (K[i]*photSet->airMass[i][j] + b[i]))/photSet->magErrs[i][j];
                    sumChiSq += reducedChi*reducedChi;
                    nDOF++;
                }
            }
            nDOF -= 2;  // 2 parms fits
            //                    if (nDOF > 0) {
            //                        chiSq[i] = sumChiSq / nDOF;
            //                    }
            chiSq[i] = sumChiSq;
            SetFitK(i, K[i], KErr[i]);
            SetFitb(i, b[i], bErr[i]);
            SetChiSqDOF(i, chiSq[i], nDOF);
            sPtr->KVals[i] = K[i];
            sPtr->KValErrs[i] = KErr[i];
            sPtr->KValsChiSq[i] = sumChiSq;
            sPtr->KValsDOF[i] = nDOF;
            sPtr->doFit[i] = true;
        } else {
            sPtr->doFit[i] = false; // signal that don't have a fit for this filter for this star
        }
        sprintf(Message, "Instr. %c Mag Airmass (%s)", filterName[i], sPtr->AUID);
        MagvsAMTitle[i]->setText(Message);

    } // filter loop

    AddDataPointData(-1, 0.0, 0.0, 0.0);  // update Mag vs AM graphs

    return true;
}


bool PhotometryTransformsDialog::FitKValsVSColor() {

    int nKVals[MAXNUMPHOTFILTERS], npts;
    double KVals[MAXNUMPHOTFILTERS][MAXNUMSTARS], KValErrs[MAXNUMPHOTFILTERS][MAXNUMSTARS];
    double wgt, sumwgtk, sumwgt, chiSq[MAXNUMPHOTFILTERS], chi[MAXNUMSTARS], colors[MAXNUMSTARS];
    char Message[200];

    // Loop over stars collecting K values and colors

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) nKVals[i] = 0;

    bool doFit[MAXNUMPHOTFILTERS][MAXNUMSTARS];
    INSTRUMENTSTAR *sPtr = instrumentStarHead;
    while (sPtr != nullptr) {
        if (sPtr->Use) {
            for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
                if (sPtr->doFit[i]) {
                    KVals[i][nKVals[i]] = sPtr->KVals[i];
                    KValErrs[i][nKVals[i]] = sPtr->KValErrs[i];
                    colors[nKVals[i]] = sPtr->color;
                    doFit[i][nKVals[i]++] = true;
                }
            }
        }
        sPtr = sPtr->next;
    }

    // Average K for b, v, r, i

    double chiCut[2]={5.0,3.0};
    for (int ichi=0; ichi<2; ichi++) {  // chi cut loop
        for (int i=0; i<4; i++) {  // filter loop over b, v, r, i
            npts = 0;
            if (nKVals[i] < 1) {
                sprintf(Message, "*** Warning - No data to compute k for filter %c\n",
                        filterName[i]);
                mainWindow->StatusPrint(Message);
                airMassCoeffs.Valid[i] = false;
            } else {
                sumwgtk = sumwgt = chiSq[i] = 0.0;
                for (int j=0; j<nKVals[i]; j++) {
                    if (ichi > 0) {
                        chi[j] = (KVals[i][j] - airMassCoeffs.K[i]) / KValErrs[i][j];
                    } else {
                        chi[j] = 0.0;
                    }
                    doFit[i][j] = (doFit[i][j] && (fabs(chi[j]) <= chiCut[ichi]) && (KValErrs[i][j] > 0.0));
                    if (doFit[i][j]) {
                        wgt = 1.0/(KValErrs[i][j]*KValErrs[i][j]);
                        sumwgtk += wgt*KVals[i][j];
                        sumwgt += wgt;
                        chiSq[i] += chi[j]*chi[j];
                        npts++;
                    }
                }
                if (sumwgt > 0.0) {
                    airMassCoeffs.K[i] = sumwgtk / sumwgt;
                    airMassCoeffs.KErr[i] = sqrt(1.0/sumwgt);
                    airMassCoeffs.Valid[i] = true;
                    airMassCoeffs.Chisq[i] = chiSq[i];
                    airMassCoeffs.DOF[i] = npts-1;
                } else {
                    airMassCoeffs.K[i] = -999.0;
                    airMassCoeffs.KErr[i] = -999.0;
                    airMassCoeffs.Valid[i] = false;
                    airMassCoeffs.Chisq[i] = -999.0;
                    airMassCoeffs.DOF[i] = 0;
                    sprintf(Message, "*** Warning - No points left to compute ave. K for filter %c\n", filterName[i]);
                    mainWindow->StatusPrint(Message);
                }
                sprintf(Message, "*** INFO - Current airmass Coeff, %c: %f +/- %f (# pts %d)\n",
                        filterName[i],  airMassCoeffs.K[i], airMassCoeffs.KErr[i], npts);
                mainWindow->StatusPrint(Message);
            }
        } // filter loop
    } // chi cut loop

    // Show results of average K's

    for (int i=0; i<4; i++) {
        if (! airMassCoeffs.Valid[i])
            continue;
        sprintf(Message, "*** INFO - Airmass Coeff for filter %c: %f +/- %f",
                filterName[i], airMassCoeffs.K[i], airMassCoeffs.KErr[i]);
        mainWindow->StatusPrint(Message);
        int npts = 0;
        double xmin, xmax, ymin, ymax, x[MAXNUMSTARS], y[MAXNUMSTARS], yErr[MAXNUMSTARS];
        xmin = ymin = 99999.0;
        xmax = ymax = -99999.0;
        for (int j=0; j<nKVals[i]; j++) {
            if ((colors[j] < 900.0) && (doFit[i][j])) {
                x[npts] = colors[j];
                y[npts] = KVals[i][j];
                yErr[npts] = KValErrs[i][j];
                if (x[npts] > xmax) xmax = x[npts];
                if (x[npts] < xmin) xmin = x[npts];
                if (y[npts] > ymax) ymax = y[npts];
                if (y[npts] < ymin) ymin = y[npts];
                AddDataPointData(i+4, x[npts], y[npts], yErr[npts]);
                npts++;
            }
        }
        double step = (xmax-xmin)/100;
        double yy = airMassCoeffs.K[i];
        for (int j=0; j<100; j++) {
            double xx = xmin + j*step;
            AddDataPointFit(i+4, xx, yy);
        }
        SetFitKPLabel(i, airMassCoeffs.K[i], airMassCoeffs.KErr[i]);
        SetChiSqDOF(i, chiSq[i], npts-1);
    }
    ui->CalibrationTabWidget->setCurrentIndex(1);

    AddDataPointData(-4, 0.0, 0.0, 0.0);

    return true;
}

bool PhotometryTransformsDialog::FitKValsVSColorDiff(DIFFPHOTSET *setPtr) {

    int nKVals[MAXNUMPHOTFILTERS], npts;
    double KVals[MAXNUMPHOTFILTERS][MAXNUMSTARS], KValErrs[MAXNUMPHOTFILTERS][MAXNUMSTARS];
    double wgt, sumwgtk, sumwgt, chiSq[MAXNUMPHOTFILTERS], chi[MAXNUMSTARS], colors[MAXNUMSTARS];
    char Message[200];

    // Loop over stars collecting K values and colors

    for (int i=0; i<MAXNUMPHOTFILTERS; i++) nKVals[i] = 0;

    bool doFit[MAXNUMPHOTFILTERS][MAXNUMSTARS];

    for (int iStar=0; iStar<setPtr->numStars; iStar++) {
        DIFFSTAR *sPtr = &setPtr->stars[iStar];
        if (sPtr->Use) {
            for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
                if (sPtr->doFit[i]) {
                    KVals[i][nKVals[i]] = sPtr->KVals[i];
                    KValErrs[i][nKVals[i]] = sPtr->KValErrs[i];
                    colors[nKVals[i]] = sPtr->color;
                    doFit[i][nKVals[i]++] = true;
                }
            }
        }
    }

    // Average K for b, v, r, i

    double chiCut[2]={5.0,3.0};
    for (int ichi=0; ichi<2; ichi++) {  // chi cut loop
        for (int i=0; i<4; i++) {  // filter loop over b, v, r, i
            npts = 0;
            if (nKVals[i] < 1) {
                sprintf(Message, "*** Warning - No data to compute k for filter %c\n",
                        filterName[i]);
                mainWindow->StatusPrint(Message);
                airMassCoeffs.Valid[i] = false;
            } else {
                sumwgtk = sumwgt = chiSq[i] = 0.0;
                for (int j=0; j<nKVals[i]; j++) {
                    if (ichi > 0) {
                        chi[j] = (KVals[i][j] - airMassCoeffs.K[i]) / KValErrs[i][j];
                    } else {
                        chi[j] = 0.0;
                    }
                    doFit[i][j] = (doFit[i][j] && (fabs(chi[j]) <= chiCut[ichi]) && (KValErrs[i][j] > 0.0));
                    if (doFit[i][j]) {
                        wgt = 1.0/(KValErrs[i][j]*KValErrs[i][j]);
                        sumwgtk += wgt*KVals[i][j];
                        sumwgt += wgt;
                        chiSq[i] += chi[j]*chi[j];
                        npts++;
                    }
                }
                if (sumwgt > 0.0) {
                    airMassCoeffs.K[i] = sumwgtk / sumwgt;
                    airMassCoeffs.KErr[i] = sqrt(1.0/sumwgt);
                    airMassCoeffs.Valid[i] = true;
                    airMassCoeffs.Chisq[i] = chiSq[i];
                    airMassCoeffs.DOF[i] = npts-1;
                } else {
                    airMassCoeffs.K[i] = -999.0;
                    airMassCoeffs.KErr[i] = -999.0;
                    airMassCoeffs.Valid[i] = false;
                    airMassCoeffs.Chisq[i] = -999.0;
                    airMassCoeffs.DOF[i] = 0;
                    sprintf(Message, "*** Warning - No points left to compute ave. K for filter %c\n", filterName[i]);
                    mainWindow->StatusPrint(Message);
                }
                sprintf(Message, "*** INFO - Current airmass Coeff, %c: %f +/- %f (# pts %d)\n",
                        filterName[i],  airMassCoeffs.K[i], airMassCoeffs.KErr[i], npts);
                mainWindow->StatusPrint(Message);
            }
        } // filter loop
    } // chi cut loop

    // Show results of average K's

    for (int i=0; i<4; i++) {
        if (! airMassCoeffs.Valid[i])
            continue;
        sprintf(Message, "*** INFO - Airmass Coeff for filter %c: %f +/- %f",
                filterName[i], airMassCoeffs.K[i], airMassCoeffs.KErr[i]);
        mainWindow->StatusPrint(Message);
        int npts = 0;
        double xmin, xmax, ymin, ymax, x[MAXNUMSTARS], y[MAXNUMSTARS], yErr[MAXNUMSTARS];
        xmin = ymin = 99999.0;
        xmax = ymax = -99999.0;
        for (int j=0; j<nKVals[i]; j++) {
            if ((colors[j] < 900.0) && (doFit[i][j])) {
                x[npts] = colors[j];
                y[npts] = KVals[i][j];
                yErr[npts] = KValErrs[i][j];
                if (x[npts] > xmax) xmax = x[npts];
                if (x[npts] < xmin) xmin = x[npts];
                if (y[npts] > ymax) ymax = y[npts];
                if (y[npts] < ymin) ymin = y[npts];
                AddDataPointData(i+4, x[npts], y[npts], yErr[npts]);
                npts++;
            }
        }
        double step = (xmax-xmin)/100;
        double yy = airMassCoeffs.K[i];
        for (int j=0; j<100; j++) {
            double xx = xmin + j*step;
            AddDataPointFit(i+4, xx, yy);
        }
        SetFitKPLabel(i, airMassCoeffs.K[i], airMassCoeffs.KErr[i]);
        SetChiSqDOF(i, chiSq[i], npts-1);
    }
    ui->CalibrationTabWidget->setCurrentIndex(1);

    AddDataPointData(-4, 0.0, 0.0, 0.0);

    return true;
}


bool PhotometryTransformsDialog::ComputeAirMassCoeffFromDiff(DIFFPHOTSET *setPtr) {

    char Message[200];
    DIFFPHOT *dpPtr;
    PHOTOMETRYSET *photSet;
    DIFFSTAR *sPtr;
    double delx, dely;

    // Init Mag vs Airmass graphs

    InitMagvsAMGraphs();
    SetGraphTabToAMCals();

    // Check that we have diff. phot. set

    if (setPtr == nullptr) return false;
    if (setPtr->numStars <= 0) return false;

    photSet = (PHOTOMETRYSET *) malloc(sizeof(PHOTOMETRYSET));
    if (photSet == nullptr) return false;

    // Loop over differential photometry, collecting mags for each star

    double magErrCut[MAXNUMPHOTFILTERS];
    int nPhots[MAXNUMPHOTFILTERS];

        // Get mag error cuts from UI

    magErrCut[0] = ui->MagErrCutSpinBox->value();
    magErrCut[1] = magErrCut[2] = magErrCut[3] = magErrCut[0];

    // Populate star list combo box

    for (int iStar=0; iStar<setPtr->numStars; iStar++) {
        sPtr = &setPtr->stars[iStar];
        ui->StarAUIDComboBox->setCurrentText(sPtr->AUID);
    }

    // Loop over stars

    int numStarsDeleted = 0;
    for (int iStar=0; iStar<setPtr->numStars; iStar++) {

        sPtr = &setPtr->stars[iStar];
        if (! sPtr->Use) continue;

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) nPhots[i] = 0;

        // Loop over photometry for this star

        dpPtr = setPtr->head;
        while (dpPtr != nullptr) {
            switch(dpPtr->Filter) {
                case 'B':
                    if (dpPtr->MagErr[iStar] <= magErrCut[0]) {
                        photSet->mags[0][nPhots[0]] = dpPtr->Mag[iStar];
                        photSet->magErrs[0][nPhots[0]] = dpPtr->MagErr[iStar];
                        photSet->airMass[0][nPhots[0]] = dpPtr->airMass;
                        photSet->doFit[0][nPhots[0]++] &= true;
                    }
                    break;
                case 'V':
                    if (dpPtr->MagErr[iStar] <= magErrCut[1]) {
                        photSet->mags[1][nPhots[1]] = dpPtr->Mag[iStar];
                        photSet->magErrs[1][nPhots[1]] = dpPtr->MagErr[iStar];
                        photSet->airMass[1][nPhots[1]] = dpPtr->airMass;
                        photSet->doFit[1][nPhots[1]++] &= true;
                    }
                    break;
                case 'R':
                    if (dpPtr->MagErr[iStar] <= magErrCut[2]) {
                        photSet->mags[2][nPhots[2]] = dpPtr->Mag[iStar];
                        photSet->magErrs[2][nPhots[2]] = dpPtr->MagErr[iStar];
                        photSet->airMass[2][nPhots[2]] = dpPtr->airMass;
                        photSet->doFit[2][nPhots[2]++] &= true;
                    }
                    break;
                case 'I':
                    if (dpPtr->MagErr[iStar] <= magErrCut[3]) {
                        photSet->mags[3][nPhots[3]] = dpPtr->Mag[iStar];
                        photSet->magErrs[3][nPhots[3]] = dpPtr->MagErr[iStar];
                        photSet->airMass[3][nPhots[3]] = dpPtr->airMass;
                        photSet->doFit[3][nPhots[3]++] &= true;
                    }
                    break;
            }
            dpPtr = dpPtr->next;
        }
        for (int i=0; i<MAXNUMPHOTFILTERS; i++) photSet->nPhots[i] = nPhots[i];

        // Check to make sure it has at least 2 measurements of each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (photSet->nPhots[i] < 3) {
                setPtr->stars[iStar].Use = false;
                break;
            }
        }
        if (! setPtr->stars[iStar].Use)
            continue;

        // Compute color

        sPtr->color = photSet->mags[0][iStar] - photSet->mags[1][iStar];

        // Fit slope (k) of mag. vs  airmass for this star

        InitMagvsAMGraphs();

        FitAirMassCoefficientsDiff(sPtr, photSet);

        // Loop to allow user to evaluate airmass fits for each star.  Terminated when user clicks finished button

        NextStarButtonClicked = PrevStarButtonClicked = DeletePointButtonClicked = DeleteStarButtonClicked = FinishedButtonClicked = false;
        DeletePointButtonClicked = UndeleteStarButtonClicked = false;
        AbortButtonClicked = false;
        NewStarSelected = false;
        WhichGraphActive = -1;
        ui->CalibrationTabWidget->setCurrentIndex(0);
        while (! FinishedButtonClicked) {

            // Wait for user action

            while ((! NextStarButtonClicked) && (! NewStarSelected) && (! DeletePointButtonClicked) &&
                   (! DeleteStarButtonClicked) && (! FinishedButtonClicked) && (! UndeleteStarButtonClicked) &&
                   (! PrevStarButtonClicked)) {
                usleep(100000);
            }

            if (NextStarButtonClicked) {  // Advance to next star in list
                iStar++;
                NextStarButtonClicked = false;
                break;
            }

            if (PrevStarButtonClicked) {  // Backup to previous star in list
                iStar--;
                PrevStarButtonClicked = false;
                break;
            }

            if (NewStarSelected) {  // Jump to star selectd in Combo box
                 iStar = ui->StarAUIDComboBox->currentIndex();
                NewStarSelected = false;
                break;
            }

            if (DeletePointButtonClicked) { // Delete a point on given plot for this star & refit
                if (WhichGraphActive < 0) {
                    mainWindow->StatusPrint("*** Info - To delete a point, must left-click on point first, then click Delete Point button");
                } else {
                    delx = MagvsAMClicked[WhichGraphActive][0];
                    dely = MagvsAMClicked[WhichGraphActive][1];
                    bool found = false;
                    for (int k=0; k<photSet->nPhots[WhichGraphActive]; k++) {
                        if ((fabs(photSet->airMass[WhichGraphActive][k]-delx) < 0.03) &&
                            (fabs(photSet->mags[WhichGraphActive][k]-dely) < 0.03)) {
                            photSet->doFit[WhichGraphActive][k] = false;
                            found = true;
                            break;
                        }
                    }
                    if (! found) {
                        mainWindow->StatusPrint("*** Info - No point found at clicked location");
                    }
                }
                DeletePointButtonClicked = false;
                WhichGraphActive = -1;
            }

            if (DeleteStarButtonClicked) {  // Delete this star from being used for anything
                if (yesNoDialog == nullptr)
                    yesNoDialog = new YesNoDialog();
                int answer = yesNoDialog->ShowTheDialog("Sure you want to delete this entire star?");
                if (answer == YES) {
                    sPtr->Use = false;
                    numStarsDeleted++;
                    sprintf(Message, "*** Info - Deleted star %s. Have %d stars left\n", sPtr->AUID, setPtr->numStars-numStarsDeleted);
                    mainWindow->StatusPrint(Message);
                }
                DeleteStarButtonClicked = false;
            }

            if (UndeleteStarButtonClicked) {  // Restore this star to be used
                if (yesNoDialog == nullptr)
                    yesNoDialog = new YesNoDialog();
                int answer = yesNoDialog->ShowTheDialog("Sure you want to undelete this star?");
                if (answer == YES) {
                    sPtr->Use = true;
                    iStar--;
                }
                UndeleteStarButtonClicked = false;
            }
        }
    }

    // Fit K values vs color for all filters

    InitKvsColorGraphs();
    FitKValsVSColorDiff(setPtr);

    AirmassDoneButtonClicked = DeletePointButtonClicked = false;
    WhichGraphActive = -1;

     // do loop to allow deleting of points

    do {
        while ((! DeletePointButtonClicked) && (! AirmassDoneButtonClicked))
            usleep(1000000);

        if (DeletePointButtonClicked && (WhichGraphActive >= 0)) {
            delx = KvsColorClicked[WhichGraphActive][0];
            dely = KvsColorClicked[WhichGraphActive][1];
            for (int iStar=0; iStar<setPtr->numStars; iStar++) {
                sPtr = &setPtr->stars[iStar];
                if ((fabs(sPtr->KVals[WhichGraphActive]-dely) < 0.05) &&
                    (fabs(sPtr->color-delx) < 0.05)) {
                    sPtr->doFit[WhichGraphActive] = false;
                    FitKValsVSColorDiff(setPtr);
                    break;
                }
            }
            DeletePointButtonClicked = false;
            WhichGraphActive = -1;
        }
    } while (! AirmassDoneButtonClicked);

    return true;
}


bool PhotometryTransformsDialog::ComputeAirMassCoeff(CALC_AM_COEFF_METHOD method, INSTRUMENTSTAR *instrumentStarHead) {

    double DelX, DelY;
    INSTRUMENTSTAR *sPtr;
    PHOTOMETRYPOINT *pPtr;
    PHOTOMETRYSET photSet;
    char Message[200];

    Q_UNUSED(method);

    // Init Mag vs Airmass graphs

    InitMagvsAMGraphs();

    SetGraphTabToAMCals();

    // Check if we have instrument stars in lists

    if (instrumentStarHead == nullptr) {
        mainWindow->StatusPrint("*** Warning - Instrument star list is empty. Click on Load Photometry to load it.\n");
        return false;
    }

    // Initial loop over stars to compute each star's mag vs airmass dependence (for each filter)

    sPtr = instrumentStarHead;
    NextStarButtonClicked = PrevStarButtonClicked = DeletePointButtonClicked = DeleteStarButtonClicked = FinishedButtonClicked = false;
    DeletePointButtonClicked = UndeleteStarButtonClicked = false;
    AbortButtonClicked = false;
    NewStarSelected = false;
    WhichGraphActive = -1;
    ui->CalibrationTabWidget->setCurrentIndex(0);
    mainWindow->StatusPrint("*** Info - Looping over all stars & filters.");

    int numStars = 0;
    while (sPtr != nullptr) {    // Loop through stars
        pPtr = sPtr->head;

        // Collect up all photometry for this star

        if (! CollectPhotometry(pPtr, &photSet)) {
            sPtr = sPtr->next;
            continue;
        }

        // Check to make sure it has at least 2 measurements of each filter

        for (int i=0; i<MAXNUMPHOTFILTERS; i++) {
            if (photSet.nPhots[i] < 3) {
                sPtr->Use = false;
                break;
            }
        }
        if (! sPtr->Use) {
            sPtr = sPtr->next;
            continue;
        }

        // Choose B-V if matched, else b-v

        if (sPtr->matchPtr != nullptr)
            sPtr->color = sPtr->matchPtr->mags[0]-sPtr->matchPtr->mags[1];
        else
            sPtr->color = photSet.mags[0][0] - photSet.mags[1][0];

        // Fit slope (k) of mag. vs  airmass for this star

        InitMagvsAMGraphs();

        FitAirMassCoefficients(sPtr, &photSet);

        if (AbortButtonClicked) return false;
        sPtr = sPtr->next;
        numStars++;
    }

    sprintf(Message, "*** Info - Starting with %d available stars", numStars);
    mainWindow->StatusPrint(Message);

    // Loop to allow user to evaluate airmass fits for each star.  Terminated when user clicks finished button

    sPtr = instrumentStarHead;
    INSTRUMENTSTAR *lastStarPicked = sPtr;

    for (int i=0; i<MAXNUMPHOTFILTERS; i++)
        for (int j=0; j<MAXNUMPHOTMAGS; j++)
            photSet.doFit[i][j] = true;             // Init all doFits to be true

    while (! FinishedButtonClicked) {

        // Show Current Star

        if (! sPtr->Use) {
            sPtr = sPtr->next;
        }

        pPtr = sPtr->head;
        if (! CollectPhotometry(pPtr, &photSet)) {
            sprintf(Message, "*** Warning - Star %s doesn't have sufficient photometry, choose another star\n", sPtr->AUID);
            mainWindow->StatusPrint(Message);
            sPtr = lastStarPicked;
        }

        // Choose B-V if matched, else b-v

        if (sPtr->matchPtr != nullptr)
            sPtr->color = sPtr->matchPtr->mags[0]-sPtr->matchPtr->mags[1];
        else
            sPtr->color = photSet.mags[0][0] - photSet.mags[1][0];

        // Fit slope (k) of mag. vs  airmass for this star

        InitMagvsAMGraphs();

        FitAirMassCoefficients(sPtr, &photSet);

        // Wait for user action

        while ((! NextStarButtonClicked) && (! NewStarSelected) && (! DeletePointButtonClicked) &&
               (! DeleteStarButtonClicked) && (! FinishedButtonClicked) && (! UndeleteStarButtonClicked) &&
               (! PrevStarButtonClicked)) {
            usleep(100000);
        }

        if (NextStarButtonClicked) {  // Advance to next star in list
            INSTRUMENTSTAR *prev = sPtr;
            do {
                sPtr = sPtr->next;
                if (sPtr == nullptr) {
                    sPtr = prev;
                    break;
                }
            } while (! sPtr->Use);
            ui->StarAUIDComboBox->setCurrentText(sPtr->AUID);
            NextStarButtonClicked = false;
        }

        if (PrevStarButtonClicked) {  // Backup to previous star in list
            INSTRUMENTSTAR *next = sPtr;
            do {
                sPtr = sPtr->prev;
                if (sPtr == nullptr) {
                    sPtr = next;
                    break;
                }
            } while (! sPtr->Use);
            ui->StarAUIDComboBox->setCurrentText(sPtr->AUID);
            PrevStarButtonClicked = false;
        }

        if (NewStarSelected) {  // Jump to star selectd in Combo box
            QString qString = ui->StarAUIDComboBox->currentText();
            QByteArray ba = qString.toLocal8Bit();
            char *AUID = ba.data();
            INSTRUMENTSTAR *isPtr = instrumentStarHead;
            while (isPtr != nullptr) {
                int iComp = strncmp(AUID, isPtr->AUID, sizeof(isPtr->AUID));
                if (iComp == 0) {
                    lastStarPicked = sPtr;
                    sPtr = isPtr;
                    break;
                }
                isPtr = isPtr->next;
            }
            NewStarSelected = false;
        }

        if (DeletePointButtonClicked) { // Delete a point on given plot for this star & refit
            if (WhichGraphActive < 0) {
                mainWindow->StatusPrint("*** Info - To delete a point, must left-click on point first, then click Delete Point button");
            } else {
                DelX = MagvsAMClicked[WhichGraphActive][0];
                DelY = MagvsAMClicked[WhichGraphActive][1];
                bool found = false;
                for (int k=0; k<photSet.nPhots[WhichGraphActive]; k++) {
                    if ((fabs(photSet.airMass[WhichGraphActive][k]-DelX) < 0.03) &&
                            (fabs(photSet.mags[WhichGraphActive][k]-DelY) < 0.03)) {
                                photSet.doFit[WhichGraphActive][k] = false;
                                found = true;
                                break;
                        }
                }
                if (! found) {
                    mainWindow->StatusPrint("*** Info - No point found at clicked location");
                }
            }
            DeletePointButtonClicked = false;
            WhichGraphActive = -1;
        }

        if (DeleteStarButtonClicked) {  // Delete this star from being used for anything
            if (yesNoDialog == nullptr)
                yesNoDialog = new YesNoDialog();
            int answer = yesNoDialog->ShowTheDialog("Sure you want to delete this entire star?");
            if (answer == YES) {
                sPtr->Use = false;
                numStars--;
                sprintf(Message, "*** Info - Deleted star %s. Have %d stars left\n", sPtr->AUID, numStars);
                mainWindow->StatusPrint(Message);
                INSTRUMENTSTAR *savePtr = sPtr;
                if (sPtr->next == nullptr) {  // At end of list, advance backward to previoius used star
                    while (sPtr != nullptr) {
                        if (sPtr->Use) {
                            break;
                        }
                        sPtr = sPtr->prev;
                    }
                    if (sPtr == nullptr) {
                        mainWindow->StatusPrint("*** Warning - you've deleted all the instrument stars...");
                        return false;
                    }
                } else {  // At middle or beginning, try going forward
                    while (sPtr != nullptr) {
                        if (sPtr->Use) {
                            break;
                        }
                        sPtr = sPtr->next;
                    }
                    if (sPtr == nullptr) {// Now at end, try going backward
                        sPtr = savePtr;
                        while (sPtr != nullptr) {
                            if (sPtr->Use) {
                                break;
                            }
                            sPtr = sPtr->prev;
                        }
                        if (sPtr == nullptr) {
                            mainWindow->StatusPrint("*** Warning - you've deleted all the instrument stars...");
                            return false;
                        }
                    }
                }
             }
            ui->StarAUIDComboBox->setCurrentText(sPtr->AUID);
            DeleteStarButtonClicked = false;
        }

        if (UndeleteStarButtonClicked) {  // Restore this star to be used
            if (yesNoDialog == nullptr)
                yesNoDialog = new YesNoDialog();
            int answer = yesNoDialog->ShowTheDialog("Sure you want to undelete this star?");
            if (answer == YES) {
                sPtr->Use = true;
            }
            UndeleteStarButtonClicked = false;
        }
    }

    // Fit K values vs color for all filters

    InitKvsColorGraphs();
    FitKValsVSColor();

    AirmassDoneButtonClicked = DeletePointButtonClicked = false;
    WhichGraphActive = -1;
    do { // do loop to allow deleting of points
        while ((! DeletePointButtonClicked) && (! AirmassDoneButtonClicked))
            usleep(1000000);

        if (DeletePointButtonClicked && (WhichGraphActive >= 0)) {
            DelX = KvsColorClicked[WhichGraphActive][0];
            DelY = KvsColorClicked[WhichGraphActive][1];
            sPtr = instrumentStarHead;
            while (sPtr != nullptr) {
                if ((fabs(sPtr->KVals[WhichGraphActive]-DelY) < 0.05) &&
                    (fabs(sPtr->color-DelX) < 0.05)) {
                    sPtr->doFit[WhichGraphActive] = false;
                    FitKValsVSColor();
                        break;
                }
            }
            DeletePointButtonClicked = false;
            WhichGraphActive = -1;
        }
    } while (! AirmassDoneButtonClicked);

    return true;
}


void PhotometryTransformsDialog::on_LoadInstrMagButton_clicked() {

    loadInstrumentMags(&instrumentStarHead);
    SetStarAUIDList(instrumentStarHead);
}

void PhotometryTransformsDialog::SetStarAUIDList(INSTRUMENTSTAR *isPtr) {

    ui->StarAUIDComboBox->clear();
    ui->StarAUIDComboBox->clearEditText();
    if (isPtr != nullptr) {
        ui->StarAUIDComboBox->setEditText(isPtr->AUID);
        while (isPtr != nullptr) {
            if (isPtr->Use)
                ui->StarAUIDComboBox->addItem(isPtr->AUID);
            isPtr = isPtr->next;
        }
    }
}


void PhotometryTransformsDialog::on_LoadStandardsButton_clicked() {

    // Get which standard field to use

    QString fieldName = ui->StandardFieldComboBox->currentText();
    QByteArray ba = fieldName.toLocal8Bit();
    char *name = ba.data();

    loadAAVSOFieldStarsByName(name, STAR_FIELD_TYPES::STANDARD_PHOT_FIELD);
}


void PhotometryTransformsDialog::on_StandardFieldComboBox_currentIndexChanged(int index) {

    Q_UNUSED(index);
}


void PhotometryTransformsDialog::on_NextStarButton_clicked() {

    NextStarButtonClicked = true;
}


void PhotometryTransformsDialog::on_DeletePointButton_clicked() {

    DeletePointButtonClicked = true;
}


void PhotometryTransformsDialog::on_DeleteStarButton_clicked() {

    DeleteStarButtonClicked = true;
}


void PhotometryTransformsDialog::on_FinishedButton_clicked() {

    FinishedButtonClicked = true;
}


void PhotometryTransformsDialog::SetFitK(int whichPlot, double K, double err) {

    char buffer[80];

    switch(whichPlot) {
        case 0: // B
            sprintf(buffer, "%6.3lf +/- %5.3lf", K, err);
            ui->BFitKLabel->setText(buffer);
            break;
        case 1: // V
            sprintf(buffer, "%6.3lf +/- %5.3lf", K, err);
            ui->VFitKLabel->setText(buffer);
            break;
        case 2: // R
            sprintf(buffer, "%6.3lf +/- %5.3lf", K, err);
            ui->RFitKLabel->setText(buffer);
            break;
        case 3: // I
            sprintf(buffer, "%6.3lf +/- %5.3lf", K, err);
            ui->IFitKLabel->setText(buffer);
            break;
    }

}


void PhotometryTransformsDialog::SetFitb(int whichPlot, double b, double err) {

    char buffer[80];

    switch(whichPlot) {
        case 0: // B
            sprintf(buffer, "%6.3lf +/- %5.3lf", b, err);
            ui->BFitbLabel->setText(buffer);
            break;
        case 1: // V
            sprintf(buffer, "%6.3lf +/- %5.3lf", b, err);
            ui->VFitbLabel->setText(buffer);
            break;
        case 2: // R
            sprintf(buffer, "%6.3lf +/- %5.3lf", b, err);
            ui->RFitbLabel->setText(buffer);
            break;
        case 3: // I
            sprintf(buffer, "%6.3lf +/- %5.3lf", b, err);
            ui->IFitbLabel->setText(buffer);
            break;
    }
}


void PhotometryTransformsDialog::SetChiSqDOF(int whichPlot, double chisq, int dof) {

    char buffer[80];

    switch(whichPlot) {
        case 0: // B
            sprintf(buffer, "%6.3lf  %i", chisq, dof);
            ui->BChiSqDOFLabel->setText(buffer);
            break;
        case 1: // V
            sprintf(buffer, "%6.3lf  %i", chisq, dof);
            ui->VChiSqDOFLabel->setText(buffer);
            break;
        case 2: // R
            sprintf(buffer, "%6.3lf  %i", chisq, dof);
            ui->RChiSqDOFLabel->setText(buffer);
            break;
        case 3: // I
            sprintf(buffer, "%6.3lf  %i", chisq, dof);
            ui->IChiSqDOFLabel->setText(buffer);
            break;
    }
}


void PhotometryTransformsDialog::on_AirmassDoneButton_clicked() {

    AirmassDoneButtonClicked = true;
}


void PhotometryTransformsDialog::SetColorFitTLabel(double T, double err) {

    char buffer[80];

    sprintf(buffer, "%6.3lf +/- %5.3lf", T, err);
    ui->ColorFitTLabel->setText(buffer);
}


void PhotometryTransformsDialog::SetColorFitZLabel(double Z, double err) {

    char buffer[80];

    sprintf(buffer, "%6.3lf +/- %5.3lf", Z, err);
    ui->ColorFitZLabel->setText(buffer);
}


void PhotometryTransformsDialog::SetColorChiSqDOFLabel(double chiSq, int dof) {

    char buffer[80];

    sprintf(buffer, "%6.3lf  %i", chiSq, dof);
    ui->ColorChiSqDOFLabel->setText(buffer);
}


void PhotometryTransformsDialog::SetFitZPColorLabel(int whichPlot, double ZPColor, double ZPColorErr) {

    char buffer[80];

    sprintf(buffer, "%6.3lf +/- %5.3lf", ZPColor, ZPColorErr);

    switch(whichPlot) {
        case 0: // B
            ui->BFitZPColorLabel->setText(buffer);
            break;
        case 1: // V
            ui->VFitZPColorLabel->setText(buffer);
            break;
        case 2: // R
            ui->RFitZPColorLabel->setText(buffer);
            break;
        case 3: // I
            ui->IFitZPColorLabel->setText(buffer);
            break;
    }
}


void PhotometryTransformsDialog::SetFitZPLabel(int whichPlot, double ZP, double ZPErr) {

    char buffer[80];

    sprintf(buffer, "%6.3lf +/- %5.3lf", ZP, ZPErr);

    switch(whichPlot) {
        case 0: // B
            ui->BFitZPLabel->setText(buffer);
            break;
        case 1: // V
            ui->VFitZPLabel->setText(buffer);
            break;
        case 2: // R
            ui->RFitZPLabel->setText(buffer);
            break;
        case 3: // I
            ui->IFitZPLabel->setText(buffer);
            break;
    }
}


void PhotometryTransformsDialog::SetFitZPChiSqLabel(int whichPlot, double chiSq, int dof) {

    char buffer[80];

    sprintf(buffer, "%6.3lf  %i", chiSq, dof);

    switch(whichPlot) {
        case 0:  // B
            ui->BZPChiSqDOFLabel->setText(buffer);
            break;
        case 1:  // V
            ui->VZPChiSqDOFLabel->setText(buffer);
            break;
        case 2:  // R
            ui->RZPChiSqDOFLabel->setText(buffer);
            break;
        case 3:  // I
            ui->IZPChiSqDOFLabel->setText(buffer);
            break;
    }

}


void PhotometryTransformsDialog::SetFitKPLabel(int whichPlot, double KP, double err) {

    char buffer[80];

    sprintf(buffer, "%6.3lf +/- %5.3lf", KP, err);

    switch(whichPlot) {
        case 0: // B
            ui->BFitKpLabel->setText(buffer);
            break;
        case 1: // V
            ui->VFitKpLabel->setText(buffer);
            break;
        case 2: // R
            ui->RFitKpLabel->setText(buffer);
            break;
        case 3: // I
            ui->IFitKpLabel->setText(buffer);
            break;
    }

}


void PhotometryTransformsDialog::SetFitBPLabel(int whichPlot, double BP, double err) {

    char buffer[80];

    Q_UNUSED(whichPlot);
    sprintf(buffer, "%6.3lf +/- %5.3lf", BP, err);
    ui->BFitbpLabel->setText(buffer);

}


void PhotometryTransformsDialog::SetBColorChiSqDOF(double chiSq, int dof) {

    char buffer[80];

    sprintf(buffer, "%6.3lf  %i", chiSq, dof);
    ui->BColorChiSqDOFLabel->setText(buffer);
}

void PhotometryTransformsDialog::on_AbortButton_clicked() {

    AbortButtonClicked = true;
}

void PhotometryTransformsDialog::BvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    MagvsAMClicked[0][1] = plottable->interface1D()->dataMainValue(dataIndex);
    MagvsAMClicked[0][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 0;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::VvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    MagvsAMClicked[1][1] = plottable->interface1D()->dataMainValue(dataIndex);
    MagvsAMClicked[1][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 1;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::RvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    MagvsAMClicked[2][1] = plottable->interface1D()->dataMainValue(dataIndex);
    MagvsAMClicked[2][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 2;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::IvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    MagvsAMClicked[3][1] = plottable->interface1D()->dataMainValue(dataIndex);
    MagvsAMClicked[3][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 3;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::BKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    KvsColorClicked[0][1] = plottable->interface1D()->dataMainValue(dataIndex);
    KvsColorClicked[0][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 0;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::VKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    KvsColorClicked[1][1] = plottable->interface1D()->dataMainValue(dataIndex);
    KvsColorClicked[1][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 1;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::RKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    KvsColorClicked[2][1] = plottable->interface1D()->dataMainValue(dataIndex);
    KvsColorClicked[2][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 2;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::IKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

    // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
    // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    KvsColorClicked[3][1] = plottable->interface1D()->dataMainValue(dataIndex);
    KvsColorClicked[3][0] = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 3;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::MagBZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

        // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
        // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    BZeroPointYClicked = plottable->interface1D()->dataMainValue(dataIndex);
    BZeroPointXClicked = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 0;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}


void PhotometryTransformsDialog::MagVZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

        // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
        // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    VZeroPointYClicked = plottable->interface1D()->dataMainValue(dataIndex);
    VZeroPointXClicked = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 1;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}


void PhotometryTransformsDialog::MagRZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

        // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
        // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    RZeroPointYClicked = plottable->interface1D()->dataMainValue(dataIndex);
    RZeroPointXClicked = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 2;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}


void PhotometryTransformsDialog::MagIZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

        // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
        // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    BZeroPointYClicked = plottable->interface1D()->dataMainValue(dataIndex);
    BZeroPointXClicked = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 3;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}


void PhotometryTransformsDialog::ColorTransformGraphClicked(QCPAbstractPlottable *plottable, int dataIndex) {

    // Get x & y of point clicked on

        // since we know we only have QCPGraphs in the plot, we can immediately access interface1D()
        // usually it's better to first check whether interface1D() returns non-zero, and only then use it.

    ColorTransformYClicked = plottable->interface1D()->dataMainValue(dataIndex);
    ColorTransformXClicked = plottable->interface1D()->dataMainKey(dataIndex);
    WhichGraphActive = 0;

    //  QString message = QString("Clicked on graph '%1' at data point #%2 with value %3 & key %4.").arg(plottable->name()).arg(dataIndex).arg(y).arg(x);
    //  mainWindow->StatusPrint(qPrintable(message));
}

void PhotometryTransformsDialog::SetGraphTabToAMCals() {

    ui->CalibrationTabWidget->setCurrentIndex(1);
}


void PhotometryTransformsDialog::SetGraphTabToAMvsColor() {

    ui->CalibrationTabWidget->setCurrentIndex(2);
}


void PhotometryTransformsDialog::SetGraphTabToColorTransforms() {

    ui->CalibrationTabWidget->setCurrentIndex(3);
}


void PhotometryTransformsDialog::SetGraphTabToZeroPoints() {

    ui->CalibrationTabWidget->setCurrentIndex(4);
}


void PhotometryTransformsDialog::SetGraphTabToCorrectedMagResid() {

    ui->CalibrationTabWidget->setCurrentIndex(5);
}

void PhotometryTransformsDialog::on_PrevStarButton_clicked() {

    PrevStarButtonClicked = true;

}


void PhotometryTransformsDialog::on_StarAUIDComboBox_editTextChanged(const QString &arg1) {

    Q_UNUSED(arg1);
    NewStarSelected = true;
}


void PhotometryTransformsDialog::on_UndeleteStarButton_clicked() {

    UndeleteStarButtonClicked = true;
}


void PhotometryTransformsDialog::on_StarAUIDComboBox_currentTextChanged(const QString &arg1) {

    Q_UNUSED(arg1);
    NewStarSelected = true;
}

