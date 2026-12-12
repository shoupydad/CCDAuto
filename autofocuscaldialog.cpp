#include "autofocuscaldialog.h"
#include "ui_autofocuscaldialog.h"
#include "externs.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "defines.h"

extern MainWindow *mainWindow;

AutoFocusCalDialog::AutoFocusCalDialog(int fullw, int fullh, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AutoFocusCalDialog)
{
    ui->setupUi(this);

    Image = new QImage(fullw, fullh, QImage::Format_RGB888);
    markedStarList = nullptr;
    Abort = false;
    ui->scrollArea->setBackgroundRole(QPalette::Dark);
    ui->scrollArea->setVisible(true);
    ui->scrollAreaWidgetContents->resize(fullw, fullh);
    ui->scrollAreaWidgetContents->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    ui->CurrentFocusImageArea->setMouseTracking(true);
    ui->CurrentFocusImageArea->setGeometry(0, 0, Image->width(), Image->height());
    Debugging = false;
    curFocusPosDebug = 0.0;
    ROIOn = false;
    ui->ROIOnCheckBox->setChecked(false);
    ROIBox.setWidth(0);
    ROIBox.setHeight(0);
}

AutoFocusCalDialog::~AutoFocusCalDialog()
{
    delete ui;
}


void AutoFocusCalDialog::on_CloseButton_clicked() {

    hide();
}


void AutoFocusCalDialog::on_SettingsButton_clicked() {

    if (autoFocusSettingsDialog == nullptr) {
        autoFocusSettingsDialog = new AutoFocusSettingsDialog();
    }

    autoFocusSettingsDialog->ShowTheDialog(&autoFocusSettings);
}


void AutoFocusCalDialog::on_AbortButton_clicked() {

    Abort = true;

}


void AutoFocusCalDialog::on_StartButton_clicked() {

    bool reTry;
    char Message[160];
    int answer, focuserPosition, iFrame, fPos;
    int numPts, numStarsMeasured, startPosition, endPosition, stepSize;
    double aveHFDsEachFrame[AFCAL_MAX_FRAMES_PER_POINT]={0}, stdDevsEachFrame[AFCAL_MAX_FRAMES_PER_POINT]={0};
    double aveHFDs[AFCAL_MAX_POINTS]={0}, focuserPositions[AFCAL_MAX_POINTS]={0}, stdDevs[AFCAL_MAX_POINTS]={0};
    double curTemp, starHFDForFrame[AFCAL_MAX_STARS_PER_FRAME]={0};
    STAR *sptr;
    AUTOFOCUSSETTINGS *settings;
    QElapsedTimer myTimer;

    Abort = false;
    InitGraphs();

    // Let user know what we are doing

    mainWindow->StatusPrint("*** Info - Starting calibration run for autofocusing\n");

    // Ask user if star list already defined?

    answer = MessageBox("Is star list already defined?", YESNO, true);
    if (answer != YES) {
        mainWindow->StatusPrint("*** Info - Please define star list and start again");
        return;
    }

    // Get current focuser position and temperature

    if (! doFocuserGetPosition(&focuserPosition)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser position. Aborted (StartButton).");
        return;
    }
    if (! doFocuserGetTemperature(&curTemp)) {
        mainWindow->StatusPrint("*** Warning - Can't get current focuser temperature. Aborted.");
        return;
    }

    settings = &autoFocusSettings;
    startPosition = focuserPosition - settings->startOffsetFromCurrent;
    endPosition = focuserPosition + settings->endOffsetFromCurrent;
    stepSize = settings->focuserInterval;

    // Main loop to acquire half flux diameters versus focus position

    numPts = 0;
//    settings->numFramesPerPosition = 1;
    settings->FunctionType = 2;
//    centerFocusPosDebug = focuserPosition;
//    Debugging = true;
    DontUpdate = true;
    for (fPos=startPosition; fPos<=endPosition; fPos+=stepSize) {

        // DEBUG - ALS

//        curFocusPosDebug = fPos;

        // Move focuser to required position

        if (! doFocuserMoveAbs(fPos)) {
            mainWindow->StatusPrint("*** Warning - Can't move focuser starting cal position. Aborted.");
            DontUpdate = false;
            return;
        }

        // Wait for focuser to stop

        usleep(3000000);  // Wait 3 seconds for focuser to move (DEBUG, ALS)

        myTimer.restart();
        do {
            if (! doFocuserIsMoving()) break;
            mainWindow->StatusPrint("*** DEBUG - Focuser moving...");
            DoMainEvents();
        } while (myTimer.elapsed() < 20000.0);


        sprintf(Message, "*** Info - Current focuser position: %d.\n", fPos);
        mainWindow->StatusPrint(Message);

        // Take set of frames at current focus position & compute average HFD for each star

        for (iFrame=0;  iFrame<settings->numFramesPerPosition; iFrame++) {
            if (! ExposeSingleFrame(CURRENTFOCUSIMAGEWINDOW)) {
                sprintf(Message, "Warning - Failed getting focus image number %d for point %d. Aborted.\n", iFrame, numPts);
                mainWindow->StatusPrint(Message);
                DontUpdate = false;
                return;
            }

            // Measure list of stars, finding HFDs

            sptr = CurrentStarList;
            numStarsMeasured = 0;
            while (sptr != nullptr) {
                if (! updateListStars(&ccd->Image, CurrentStarList)) {

                    // Stars shifted?  Ask user what to do...

                    sprintf(Message, "*** Warning - failed to update list star positions for current image.");
                    mainWindow->StatusPrint(Message);
                    if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTFOCUSIMAGEWINDOW)) {
                        DontUpdate = false;
                        return;
                    }
                    if (! reTry) {
                        continue;
                    }
                }
                if (! doHalfFluxDiameter(&ccd->Image, sptr)) {
                    sprintf(Message, "*** Warning - Invalid HFD of %lf (Star#%d, x: %lf, y: %lf). Abort.\n",
                            sptr->hfd, numStarsMeasured, sptr->x, sptr->y);
                } else {
                    starHFDForFrame[numStarsMeasured] = sptr->hfd;
                    sprintf(Message, "Star: #%d, x: %lf, y: %lf, Flux:%lf, HFD: %lf\n", numStarsMeasured, sptr->x, sptr->y,
                            sptr->flux, starHFDForFrame[numStarsMeasured]);
                    numStarsMeasured++;
                }
                mainWindow->StatusPrint(Message);
                sptr = sptr->next;
            }
            CalcAveStdDev(starHFDForFrame, numStarsMeasured, &aveHFDsEachFrame[iFrame], &stdDevsEachFrame[iFrame]);
            sprintf(Message, "*** Info - Pos: %d, Frame: %d, aveHFD: %lf", fPos, iFrame, aveHFDsEachFrame[iFrame]);
            mainWindow->StatusPrint(Message);
            DoMainEvents();
            if (Abort) {
                int answer = MessageBox("Sure you want to abort autofocus?", YESNO, true);
                if (answer == YES) {
                    DontUpdate = false;
                    return;
                } else
                    Abort = false;
            }
        }

        if (settings->numFramesPerPosition > 1) {
            CalcAveStdDev(aveHFDsEachFrame, iFrame, &aveHFDs[numPts], &stdDevs[numPts]);
        } else {
            aveHFDs[numPts] = aveHFDsEachFrame[0];
            stdDevs[numPts] = stdDevsEachFrame[0];
        }
        focuserPositions[numPts] = fPos;
        if (stdDevs[numPts] <= 0.0) stdDevs[numPts] = 0.1;
        AddGraphPoint(focuserPositions[numPts], aveHFDs[numPts], stdDevs[numPts], 0);

        numPts++;
    }

    // Fit data to required function

    if (settings->FunctionType <= 5) { // Fit to polynomial (FunctionType is order)

        if (doPolyFit(focuserPositions, aveHFDs, stdDevs, numPts, settings->fitParms, settings->FunctionType) > 1000.0) {
            mainWindow->StatusPrint("*** Warning - Fit to autofocus data failed. Aborted.");
            return;
        }
        mainWindow->StatusPrint("*** Info - Poly fit results:\n");
        sprintf(Message, "   order: %d\n", settings->FunctionType);
        mainWindow->StatusPrint(Message);
        for (int i=0; i<=settings->FunctionType; i++) {
            sprintf(Message, "      Parm[%d] = %lf\n", i, settings->fitParms[i]);
            mainWindow->StatusPrint(Message);
        }
    }

    // Compute true focus position (focuser position at minimum of fitted function, just simple linear search)

    double yMin = 99999.0;
    double y;
    double *p = settings->fitParms;
    int fPosAtyMin = 0;
    for (fPos=startPosition; fPos<=endPosition; fPos+=stepSize/10.0) {
        y = p[settings->FunctionType];
        for (int i=settings->FunctionType-1; i>=0; i--) {
            y = y*fPos + p[i];
        }
        AddGraphPoint(fPos, y, 0.0, 1);
        if (y < yMin) {
            yMin = y;
            fPosAtyMin = fPos;
        }
    }
    sprintf(Message, "*** Info - Best focuser position: %d.\n", fPosAtyMin);
    mainWindow->StatusPrint(Message);

    // Move focuser to this position

    if (! doFocuserMoveAbs(fPosAtyMin)) {
        mainWindow->StatusPrint("*** Warning - Can't move focuser to best focus position. Aborted.");
        return;
    }

    Debugging = false;
    return;
}

void AutoFocusCalDialog::AddGraphPoint(double x, double y, double yErr, int whichGraph) {

    ui->FocusCustomPlot->graph(whichGraph)->addData(x, y);
    if (whichGraph == 0) errorBars->addData(yErr);
    ui->FocusCustomPlot->rescaleAxes();
    ui->FocusCustomPlot->replot();

}


void AutoFocusCalDialog::InitGraphs() {

    // Delete any previously defined structures

    ui->FocusCustomPlot->clearGraphs();

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);

    ui->FocusCustomPlot->addGraph();
    ui->FocusCustomPlot->graph(0)->setName("Mean HFD Data");
    ui->FocusCustomPlot->graph(0)->setPen(QPen(Color[0]));
    ui->FocusCustomPlot->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->FocusCustomPlot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));

    ui->FocusCustomPlot->addGraph();
    ui->FocusCustomPlot->graph(1)->setName("HFD Data");
    ui->FocusCustomPlot->graph(1)->setPen(QPen(Color[1]));
    ui->FocusCustomPlot->graph(1)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->FocusCustomPlot->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->FocusCustomPlot->legend->setVisible(true);
    ui->FocusCustomPlot->legend->setFont(QFont("Helvetica",9));
    ui->FocusCustomPlot->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->FocusCustomPlot->xAxis->ticker()->setTickCount(9);
    ui->FocusCustomPlot->xAxis->setNumberFormat("f");
    ui->FocusCustomPlot->xAxis->setNumberPrecision(3);
    ui->FocusCustomPlot->xAxis->moveRange(-10);
    ui->FocusCustomPlot->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->FocusCustomPlot->axisRect()->setupFullAxesBox();
    ui->FocusCustomPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);

    char title[80];
    sprintf(title, "Auto Focus Graph");
    QCPTextElement *VCTitle = new QCPTextElement(ui->FocusCustomPlot, title, QFont("sans", 17, QFont::Bold));
    if (ui->FocusCustomPlot->plotLayout()->rowCount() == 1) {
        ui->FocusCustomPlot->plotLayout()->insertRow(0);
        ui->FocusCustomPlot->plotLayout()->addElement(0, 0, VCTitle);
    }

    ui->FocusCustomPlot->yAxis->setLabel("Average Half Flux Diameter (Pixel)");
    ui->FocusCustomPlot->xAxis->setLabel("Focus Position");

    errorBars = new QCPErrorBars(ui->FocusCustomPlot->xAxis, ui->FocusCustomPlot->yAxis);
    errorBars->removeFromLegend();
    errorBars->setAntialiased(false);
    errorBars->setDataPlottable(ui->FocusCustomPlot->graph(0));
    errorBars->setPen(QPen(QColor(180,180,180)));
}





void AutoFocusCalDialog::SetImage(QImage *imagePtr) {

    ui->CurrentFocusImageArea->setImage(imagePtr);
}


void AutoFocusCalDialog::SetCurrentPixelX(const char *text) {

    ui->CurrentPixelXLabel->setText(text);
}


void AutoFocusCalDialog::SetCurrentPixelY(const char *text) {

    ui->CurrentPixelYLabel->setText(text);
}


void AutoFocusCalDialog::SetCurrentPixelValue(const char *text) {

    ui->CurrentPixelValueLabel->setText(text);
}


void AutoFocusCalDialog::SetCurrentImageMin(const char *text) {

    ui->CurrentImageMinLabel->setText(text);
}


void AutoFocusCalDialog::SetCurrentImageMax(const char *text) {

    ui->CurrentImageMaxLabel->setText(text);
}


void AutoFocusCalDialog::SetCurrentImageAve(const char *text) {

    ui->CurrentImageAveLabel->setText(text);
}


void AutoFocusCalDialog::SetSkyFlux(const char *text) {

    ui->SkyFluxLabel->setText(text);
}


void AutoFocusCalDialog::SetStarFlux(const char *text) {

    ui->StarFluxLabel->setText(text);
}


void AutoFocusCalDialog::SetDisplayBgnd(int background) {

    ui->DisplayBgndSpinBox->setValue(background);
}

void AutoFocusCalDialog::SetDisplayGamma(double gamma) {

    ui->DisplayGammaSpinBox->setValue(gamma);
}


void AutoFocusCalDialog::SetDisplayRange(int range) {

    ui->DisplayRangeSpinBox->setValue(range);
}


void AutoFocusCalDialog::ClearMarkedStarList() {

    STAR *sptr, *next;
    sptr = markedStarList;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    markedStarList = nullptr;
    ui->CurrentFocusImageArea->update();

    return;
}


void AutoFocusCalDialog::FlipImageIfRequested() {

    return;
}


void AutoFocusCalDialog::ShowThisWindow() {

    ui->CurrentFocusImageArea->SetWhichWindow(CURRENTFOCUSIMAGEWINDOW);
//    InitGraphs();

    this->show();
}


void AutoFocusCalDialog::HideThisWindow() {

    this->hide();
}


void AutoFocusCalDialog::GetDisplayBngd(int *background) {

    *background = ui->DisplayBgndSpinBox->value();
}


void AutoFocusCalDialog::GetDisplayRange(int *range) {

    *range = ui->DisplayRangeSpinBox->value();
}


void AutoFocusCalDialog::GetDisplayGamma(double *value) {

    *value = ui->DisplayGammaSpinBox->value();
}


void AutoFocusCalDialog::SetStellarPSFX(const char *text) {

    ui->StellarPSFXLabel->setText(text);
}


void AutoFocusCalDialog::SetStellarPSFY(const char *text) {

    ui->StellarPSFYLabel->setText(text);
}


void AutoFocusCalDialog::SetStellarPSFMax(const char *text) {

    ui->StellarPSFMaxLabel->setText(text);
}


void AutoFocusCalDialog::SetStellarPSFFWHM(const char *text) {

    ui->StellarPSFFWHMLabel->setText(text);
}


void AutoFocusCalDialog::SetStellarPSFChiSq(const char *text) {

    ui->StellarPSFChiSqLabel->setText(text);
}


bool AutoFocusCalDialog::isPSFPlotChecked() {

    return ui->PSFPlotCheckBox->isChecked();
}

void AutoFocusCalDialog::MarkStar(double x, double y) {

    STAR *newptr, *sptr, *prev;

    newptr = (STAR *) malloc(sizeof(STAR));
    if (newptr == nullptr)
        return;
    newptr->x = x;
    newptr->y = y;
    newptr->next = nullptr;
    prev = nullptr;
    sptr = markedStarList;
    while (sptr != nullptr) {
        if ((abs(newptr->x-sptr->x) < 1.0) &&
                (abs(newptr->y-sptr->y) < 1.0)) { // star already in list
            free(newptr);
            return;
        }
        prev = sptr;
        sptr = sptr->next;
    }
    if (prev == nullptr) {
        markedStarList = newptr;
    } else {
        prev->next = newptr;
    }

    ui->CurrentFocusImageArea->update();
    return;
}




void AutoFocusCalDialog::UnmarkStar(double x, double y) {

    STAR *sptr, *prev;

    sptr = markedStarList;
    prev = nullptr;
    while (sptr != nullptr) {
        if ((abs(sptr->x-x)<1.0) && (abs(sptr->y-y)<1.0)) {
            if (prev == nullptr)
                markedStarList = sptr->next;
            else
                prev->next = sptr->next;
            free(sptr);
            AutoFocusCalDialog::repaint();
//            AutoFocusCalDialog::FormPtr->Refresh();
            return;
        } else {
            prev = sptr;
            sptr = sptr->next;
        }
    }
    return;
}


void AutoFocusCalDialog::GetStellarPSFX(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFXLabel->text()), len);
}


void AutoFocusCalDialog::GetStellarPSFY(char *text, size_t len ) {

    strncpy(text, qPrintable(ui->StellarPSFYLabel->text()), len);
}


void AutoFocusCalDialog::GetStellarPSFMax(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFMaxLabel->text()), len);
}


void AutoFocusCalDialog::GetStellarPSFFWHM(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFFWHMLabel->text()), len);
}


void AutoFocusCalDialog::GetSkyFlux(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SkyFluxLabel->text()), len);
}


void AutoFocusCalDialog::GetStarFlux(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StarFluxLabel->text()), len);
}


void AutoFocusCalDialog::GetPhotometryMag(char *text, size_t len) {

    strncpy(text, qPrintable(ui->PhotometryMagLabel->text()), len);
}


void AutoFocusCalDialog::SetPhotometryMag(const char *text) {

    ui->PhotometryMagLabel->setText(text);
}

void AutoFocusCalDialog::SetStellarPSFRA(const char *text) {

    ui->StellarPSFRALabel->setText(text);
}


void AutoFocusCalDialog::SetStellarPSFDEC(const char *text) {

    ui->StellarPSFDECLabel->setText(text);
}


void AutoFocusCalDialog::PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light) {

    if (ui->FlipVerticalCheckBox->isChecked())
        *frameY = pictY;
    else
        *frameY = light->h - pictY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *frameX = light->w - pictX;
    else
        *frameX = pictX;
}


void AutoFocusCalDialog::FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light) {

    if (ui->FlipVerticalCheckBox->isChecked())
        *pictY = frameY;
    else
        *pictY = light->h - frameY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *pictX = light->w - frameX;
    else
        *pictX = frameX;

}


void AutoFocusCalDialog::SetScrollAreaSize(int width, int height) {

    ui->scrollAreaWidgetContents->resize(width, height);
}


void AutoFocusCalDialog::on_ScaleToFitCheckBox_clicked(bool checked) {


    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->scrollArea->width()-14;
    int imageWidth = Image->width();

    if (checked) {
        prevZoom = ui->CurrentFocusImageArea->GetCurrentZoom();
        prevScrollXPos = (ui->scrollArea->horizontalScrollBar()->value() + ui->scrollArea->width()/2)*prevZoom;
        prevScrollYPos = (Image->height() - ui->scrollArea->verticalScrollBar()->value() - ui->scrollArea->height()/2)*prevZoom;
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = prevZoom;
        x = prevScrollXPos;
        y = prevScrollYPos;
    }

    ui->CurrentFocusImageArea->zoomImage(zoomFactor, x, y);

}


bool AutoFocusCalDialog::isROIOn() {

    return ROIOn;
}

void AutoFocusCalDialog::on_ROIOnCheckBox_clicked(bool checked) {

    if (! checked) {
        ROIBox = ui->CurrentFocusImageArea->GetROIBox();
        ui->CurrentFocusImageArea->setImage(Image);
    }

    ROIOn = checked;
}

void AutoFocusCalDialog::SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom) {

    int viewPortWidth, viewPortHeight;
    int maxScrollX, maxScrollY, scrollXPos, scrollYPos;
    viewPortWidth = ui->scrollArea->width();
    viewPortHeight = ui->scrollArea->height();
    maxScrollX = imageWidth - viewPortWidth;
    maxScrollY = imageHeight - viewPortHeight;

    // if x or y < 0, use saved position

    if ((x < 0) || (y < 0)) {
        //        x = savedScrollXPos;
        //        y = savedScrollYPos;
        x = (ui->scrollArea->horizontalScrollBar()->value() + ui->scrollArea->width()/2)*prevZoom;
        y = (Image->height() - ui->scrollArea->verticalScrollBar()->value() - ui->scrollArea->height()/2)*prevZoom;
    } else {
        //        savedScrollXPos = x;
        //        savedScrollYPos = y;
    }

    if (maxScrollX > 0) {
        scrollXPos = x/curZoom-viewPortWidth/2;
        //        scrollXPos = (curZoom-1.0) * x + ui->scrollArea->horizontalScrollBar()->value();
        scrollXPos = qMin(scrollXPos, maxScrollX);
        scrollXPos = qMax(0, scrollXPos);
        ui->scrollArea->horizontalScrollBar()->setValue(scrollXPos);
    } else {
        ui->scrollArea->horizontalScrollBar()->setValue(0);
    }

    if (maxScrollY > 0) {
        scrollYPos = (imageHeight-y/curZoom)-viewPortHeight/2;
        //        scrollYPos = (curZoom-1.0) * (imageHeight-y) + ui->scrollArea->verticalScrollBar()->value();
        scrollYPos = qMin(scrollYPos, maxScrollY);
        scrollYPos = qMax(0, scrollYPos);
        ui->scrollArea->verticalScrollBar()->setValue(scrollYPos);
    } else {
        ui->scrollArea->verticalScrollBar()->setValue(0);
    }
}
