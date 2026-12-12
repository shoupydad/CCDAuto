#include "spectraimagewindow.h"
#include "ui_spectraimagewindow.h"
#include "defines.h"
#include "externs.h"
#include "doroutines.h"
#include "mainwindow.h"
#include <math.h>

extern MainWindow *mainWindow;


SpectraImageWindow::SpectraImageWindow(int fullw, int fullh, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SpectraImageWindow)
{
    ui->setupUi(this);
    Image = new QImage(fullw, fullh, QImage::Format_RGB888);

    ui->ImageScrollArea->setBackgroundRole((QPalette::Dark));
    ui->ImageScrollArea->setVisible(true);
    ui->ImageScrollAreaWidgetContents->resize(fullw, fullh);
    ui->ImageScrollAreaWidgetContents->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    ui->ImageImageArea->setMouseTracking(true);
    Title = nullptr;
    numPeaksFound = 0;
    for (int i=0; i<MAX_NUM_ECHELLE_APERATURES; i++) {
        spectraData.calContSpectra[i].numPoints = 0;
        spectraData.calContSpectra[i].orderNum = -1;
        spectraData.calContAps[i].numPoints = 0;
        spectraData.objectSpectra[i].numPoints = 0;
        spectraData.objectSpectra[i].orderNum = -1;
        spectraData.objectAps[i].numPoints = 0;
        spectraData.calBLSpectra[i].numPoints = 0;
        spectraData.calBLSpectra[i].orderNum = -1;
        spectraData.dispersion[i].numLines = 0;
        spectraData.dispersion[i].fit.chiSq = -1.0;
        peaksFoundX[i] = 0;
        peaksFoundY[i] = 0;
    }
//    connect(ui->DataCustomPlot1, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePress(QMouseEvent*)));
    whichGraphIsDisplayed = SPECTRAWINDOW_GRAPHTYPE_NOGRAPH;
    currentAperaturePlotted = -1;
    spectraData.refLineList.numLines = 0;

    // setup policy and connect slot for context menu popup:

    ui->DataCustomPlot1->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->DataCustomPlot1, SIGNAL(customContextMenuRequested(QPoint)), this, SLOT(contextMenuRequest(QPoint)));

    ui->PlotPixelRadioButton->setChecked(true);
    ui->ShowApsCheckBox->setChecked(false);
    ShowApsOnImage = false;

}


SpectraImageWindow::~SpectraImageWindow()
{
    delete ui;
}


void SpectraImageWindow::mousePress(QMouseEvent *mEvent) {


//    int x = mEvent->position().x();
//    int y = mEvent->position().y();
    int whichButton = mEvent->button();

    // Check which button pressed

    switch (whichButton) {

        case Qt::LeftButton:    // Do ...
            break;

        case Qt::RightButton:   // Do ...
            if (whichGraphIsDisplayed == SPECTRAWINDOW_GRAPHTYPE_APPEAKS) {

            }
            break;

        case Qt::MiddleButton:  // Do...

        default:  // unimplemented button, do nothing
            break;
    }

}


void SpectraImageWindow::SetFitChiSq(double chiSq) {

    char buffer[80];

    sprintf(buffer, "%0.2lf", chiSq);
    ui->ChiSqLabel->setText(buffer);
}


void SpectraImageWindow::SetOrderFitChiSq(double chiSq) {

    char buffer[80];

    sprintf(buffer, "%0.2lf", chiSq);
    ui->OrderChiSqLabel->setText(buffer);
}


void SpectraImageWindow::SetFitOrder(int order) {

    ui->FitOrderSpinBox->setValue(order);
}


int  SpectraImageWindow::GetFitOrder() {

    return ui->FitOrderSpinBox->value();
}


void SpectraImageWindow::SetOrderFitOrder(int order) {

    ui->OrderFitOrderSpinBox->setValue(order);
}


int  SpectraImageWindow::GetOrderFitOrder() {

    return ui->OrderFitOrderSpinBox->value();
}

void SpectraImageWindow::SetFitParms(double *parms, int nParms) {

    char buffer[80];

    for (int i=0; i<nParms; i++) {
        sprintf(buffer, "Parm%i: %g", i+1, parms[i]);
        switch (i+1) {
            case 1:
                ui->Parm1Label->setText(buffer);
                break;
            case 2:
                ui->Parm2Label->setText(buffer);
                break;
            case 3:
                ui->Parm3Label->setText(buffer);
                break;
            case 4:
                ui->Parm4Label->setText(buffer);
                break;
            case 5:
                ui->Parm5Label->setText(buffer);
                break;
            case 6:
                ui->Parm5Label->setText(buffer);
                break;
        }
    }
}


void SpectraImageWindow::contextMenuRequest(QPoint pos) {

    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // See if one of the aperture label items was clicked on

    selectedPos.setX(ui->DataCustomPlot1->axisRect()->axis(QCPAxis::atBottom, 0)->pixelToCoord(pos.x()));
    selectedPos.setY(ui->DataCustomPlot1->axisRect()->axis(QCPAxis::atLeft, 0)->pixelToCoord(pos.y()));

    // Current graph is an aperture peak plot

    if (GetGraphType() == SPECTRAWINDOW_GRAPHTYPE_APPEAKS) {
        int nItems = ui->DataCustomPlot1->itemCount();
        bool apClickedOn = false;
        for (int i=0; i<nItems; i++) {
            double temp = ui->DataCustomPlot1->item(i)->selectTest(pos, false);
            if (temp <= 4) {
                apIndex = i+1;
                char text[80];
                sprintf(text, "Delete aperature #%i", apIndex);
                menu->addAction(text, this, SLOT(deleteAperture()));
                sprintf(text, "Set aperture #%i width", apIndex);
                menu->addAction(text, this, SLOT(setApertureWidth()));
                sprintf(text, "Move aperture #%i", apIndex);
                menu->addAction(text, this, SLOT(moveAperture()));
                apClickedOn = true;
                break;
            }
        }

        if (! apClickedOn) {
            menu->addAction("Add aperture", this, SLOT(addAperture()));
            menu->addAction("Delete all apertures", this, SLOT(deleteAllAps()));
        }
        menu->popup(ui->DataCustomPlot1->mapToGlobal(pos));
    }

    // Current graph is an bright line spectra (for ID'ing lines)

    if (GetGraphType() == SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA) {
        int nItems = ui->DataCustomPlot1->itemCount();
        bool lineClickedOn = false;
        for (int i=0; i<nItems; i++) {
            double temp = ui->DataCustomPlot1->item(i)->selectTest(pos, false);
            if (temp <= 4) {
                lineNum = i+1;
                char text[80];
                sprintf(text, "Delete line #%i", lineNum);
                menu->addAction(text, this, SLOT(deleteLine()));
                lineClickedOn = true;
                break;
            }
        }

        if (! lineClickedOn) {
            menu->addAction("Add line", this, SLOT(addLine()));
            menu->addAction("List all lines", this, SLOT(listAllLines()));
            menu->addAction("Delete all lines", this, SLOT(deleteAllLines()));
        }
        menu->popup(ui->DataCustomPlot1->mapToGlobal(pos));

    }
}

void SpectraImageWindow::listAllLines() {

    char Message[200];
    DISPERSION *dPtr;

    int apNum = GetApertureNum();
    dPtr = &spectraData.dispersion[apNum-1];
    mainWindow->StatusPrint("Line #  PixelPos  fitLambda Lambda    SigmaLambda");
    for (int i=0; i<dPtr->numLines; i++) {
        sprintf(Message, "%6d    %8.3lf  %8.3lf  %8.3lf  %6.3lf", i+1, dPtr->lines[i].pixelPos, dPtr->lines[i].fitWaveLength,
                dPtr->lines[i].waveLength, (dPtr->lines[i].waveLength-dPtr->lines[i].fitWaveLength));
        mainWindow->StatusPrint(Message);
    }
}


void SpectraImageWindow::deleteLine() {

    char Question[160];
    char Message[160];
    DISPERSION *dPtr;

    int apNum = GetApertureNum();

    dPtr = &spectraData.dispersion[apNum-1];

    sprintf(Question, "Sure you want to delete line #%i?", lineNum);
    if (yesNoDialog == nullptr) {
        yesNoDialog = new YesNoDialog();
    }

    if (yesNoDialog->ShowTheDialog(Question) != YES) return;

    if ((lineNum <= 0) || (lineNum > dPtr->numLines)) {
        sprintf(Message, "*** Warning - Invalid line # to delete: #%i", lineNum);
        mainWindow->StatusPrint(Message);
        return;
    }

    for (int iLine=lineNum-1; iLine<dPtr->numLines-1; iLine++) {
        dPtr->lines[iLine].pixelPos = dPtr->lines[iLine+1].pixelPos;
        dPtr->lines[iLine].waveLength = dPtr->lines[iLine+1].waveLength;
        dPtr->lines[iLine].fitWaveLength = dPtr->lines[iLine+1].fitWaveLength;
    }
    dPtr->numLines--;

    PlotCurrentGraph();
//    drawIDLineLabels();
}


void SpectraImageWindow::addLine() {

    char Question[160], Message[200];
    double lambda, window;
    int start, end, numLines, apNum;
    bool isPlottedvsWavelength;

    sprintf(Question, "Sure you want to add a line here?");
    if (yesNoDialog == nullptr) {
        yesNoDialog = new YesNoDialog();
    }

    if (yesNoDialog->ShowTheDialog(Question) != YES) return;

    // Get selected position as new peak

    apNum = GetApertureNum();
    numLines = spectraData.dispersion[apNum-1].numLines;

        // Find line position near selected point by finding weighted average

    isPlottedvsWavelength = ui->PlotWavelengthRadioButton->isChecked();
    SPECTRA *sPtr = &spectraData.calBLSpectra[apNum-1];
    DISPERSION *dPtr = &spectraData.dispersion[apNum-1];
    if (isPlottedvsWavelength)
        window = IDLINE_FIND_WINDOW_LAMBDA;
    else
        window = IDLINE_FIND_WINDOW_PIXEL;
    start = fmax(0, selectedPos.x()-window);
    end   = selectedPos.x()+window;
    bool foundStart=false, foundEnd=false;
    double x[100], y[100];
    for (int i=0; i<sPtr->numPoints; i++) {
        double x;
        if (! isPlottedvsWavelength) {
            x = sPtr->points[i].x;
            if (! foundStart && (x >= start)) {
                start = i;
                foundStart = true;
            }
            if (! foundEnd && (x >= end)) {
                end = i;
                foundEnd = true;
            }
        } else {
            x = sPtr->points[i].lambda;
            if (! foundStart && (x <= start)) {
                start = i;
                foundStart = true;
            }
            if (! foundEnd && (x <= end)) {
                end = i;
                foundEnd = true;
            }
        }
        if (foundStart & foundEnd) break;
    }
    if (! foundEnd) end = sPtr->numPoints-1;
    if (isPlottedvsWavelength) {
        int save = start;
        start = end;
        end = save;
    }

    int nPts = 0;
    if (start < 0) start = 0;
    if (end >= MAX_NUM_AP_POINTS) end = MAX_NUM_AP_POINTS - 1;
    for (int i=start; i<end; i++) {
        x[nPts] = sPtr->points[i].x;
        y[nPts++] = sPtr->points[i].y;
        if (nPts >= 100) break;
    }
    double peak, pos, width;
    CalcIDLineMeanFWHM(x, y, nPts, &peak, &pos, &width);
    FitIDLineProfile(x, y, nPts, &peak, &pos, &width);
    dPtr->lines[numLines].pixelPos = pos;
    dPtr->lines[numLines].fitWaveLength = -999.0;
    dPtr->lines[numLines].waveLength = -999.0;

    // if have fit, compute new line's wavelength

    if (dPtr->fit.chiSq >= 0) {
        lambda = 0;
        for (int i=0; i<=dPtr->fit.fitOrder; i++) {
            lambda += dPtr->fit.fitParms[i]*pow(pos,i);
        }
    } else { // no fit
        lambda = 0.0;
    }

    // Ask user to update lambda

    if (queryRDialog == nullptr) {
        queryRDialog = new QueryRDialog();
    }

    if (! queryRDialog->QueryR("Enter wavelength for line", &lambda, " (A)", 300.0, 10000.0)) {
        return;
    }

    // chose line for reference line list if close to input

    int iAtMin=0;
    double min=9999.0, del;
    for (int i=0; i<spectraData.refLineList.numLines; i++) {
        del = fabs(lambda-spectraData.refLineList.lines[i].wavelength);
        if (del < min) {
            min = del;
            iAtMin = i;
        }
    }

    if (min < 5.0)
        lambda = spectraData.refLineList.lines[iAtMin].wavelength;
    dPtr->lines[numLines].waveLength = lambda;

    // Update number of lines

    dPtr->numLines++;

    // Sort lines in increasing order first by aperature #, then by wavelength

    sortIDLines();

    // Draw labels for lines on graph

//    drawIDLineLabels();
    PlotCurrentGraph();

    // Show new list of lines to user

    mainWindow->StatusPrint("New ID Line List:\n"
                            "ID #\t PixelX\t Wavelength(A)\t Fit Wavelength(A)\t Sigma(A)");
    for (int iLine=0; iLine<dPtr->numLines; iLine++) {
        double sigma = dPtr->lines[iLine].waveLength - dPtr->lines[iLine].fitWaveLength;
        sprintf(Message, "%5i\t %6i\t %13.4lf\t\t %17.4lf\t\t %8.2lf", iLine+1, int(dPtr->lines[iLine].pixelPos),
                dPtr->lines[iLine].waveLength, dPtr->lines[iLine].fitWaveLength, sigma);
        mainWindow->StatusPrint(Message);
    }
}


bool SpectraImageWindow::CalcIDLineMeanFWHM(double *x, double *y, int nPts, double *Peak, double *pos, double *fwhm) {

    *Peak = *pos = *fwhm = -999.0;

    // Find peak

    int max = -999.0;
    int iAtMax=0;
    for (int i=0; i<nPts; i++) {
        if (y[i] > max) {
            max = y[i];
            iAtMax = i;
        }
    }
    *Peak = max;

    // Find FWHM

    double halfPeak = *Peak/2.0;
    bool foundLower=false, foundUpper=false;
    int lowerIndex=0, upperIndex=nPts;
    for (int i=0; i<nPts/2; i++) {
        int j = fmax(iAtMax-i, 0);
        if ((y[j] <= halfPeak) && (! foundLower)) {
            foundLower = true;
            lowerIndex = j;
        }
        j = fmin(iAtMax+i, nPts);
        if ((y[j] <= halfPeak) && (! foundUpper)) {
            foundUpper = true;
            upperIndex = j;
        }
        if (foundLower && foundUpper) break;
    }
    if ((! foundLower) || (! foundUpper)) return false;
    *fwhm = upperIndex - lowerIndex;

    // Find weight mean position

    double sum = 0.0;
    double wgtSum = 0.0;
    for (int i=lowerIndex; i<=upperIndex; i++) {
        sum += y[i] * x[i];
        wgtSum += y[i];
    }
    if (wgtSum > 0) {
        *pos = sum/wgtSum;
    } else {
        return false;
    }

    return true;
}


bool SpectraImageWindow::FitIDLineProfile(double *x, double *z, int nPts, double *Peak, double *pos, double *width) {

    double max, xAtMax, parms[4], y[100]={0.0};
    double alambda, chisq, sig[100];
    double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS];
    double ochisq;
    bool Success;
    char Message[200];

    // Find a peak near start position

    max = xAtMax = -999.0;
    for (int i=0; i<nPts; i++) {
        if (z[i] > max) {
            max = z[i];
            xAtMax = x[i];
        }
        sig[i] = sqrt(fmax(1.0,z[i]));
    }
    *Peak = max;
    *pos = xAtMax;

    // Fit data to a 1D Gaussian

    parms[0] = xAtMax;  // Starting center
    parms[1] = *width/2.34;    // Starting width
    parms[2] = *Peak;   // Starting peak;
    parms[3] = 0.0;     // Starting constant background;

    alambda = -1.0;
    fitFunctionType = FIT_FUNCTION_GAUSSIAN1D;
    Success = mrqmin(x, y, z, sig, nPts, parms, covar, alpha, &chisq, &alambda, 4);
    if (! Success) {
        chisq = -1.0;
        return false;
    }

    do {
        ochisq = chisq;
        Success = mrqmin(x, y, z, sig, nPts, parms, covar, alpha, &chisq, &alambda, 4);
        if (! Success) {
            chisq = -2.0;
            return false;
        }
    } while (((chisq>=ochisq) || (fabs(ochisq-chisq)>1.0)) &&
             (fabs(log10(alambda)) < 30.0));

    alambda = 0.0;
    Success = mrqmin(x, y, z, sig, nPts, parms, covar, alpha, &chisq, &alambda, 4);
    if (! Success) {
        chisq = -3.0;
        return false;
    }
    *Peak = parms[2];
    *width = parms[1];
    *pos = parms[0];

    // Show summary of results

    sprintf(Message, "Summary of id line fit results:\n Peak=%lf, Pos=%lf, width=%lf", *Peak, *pos, *width);
    mainWindow->StatusPrint(Message);

    for (int i=0; i<nPts; i++) {
        double fitY = gaussian1D(*Peak, *width, *pos, x[i]);
        AddGraphPoint1(x[i], fitY, 0.0, 1);
    }
    ui->DataCustomPlot1->rescaleAxes();
    ui->DataCustomPlot1->replot();

//    *ChiSq = chisq/NumPoints;

    return true;
}


void SpectraImageWindow::sortIDLines() {

    int numLines;
    DISPERSION *dPtr;
    IDLINE saveID;

    // Sort ID lines by aperature, then by x position

    for (int apNum=1; apNum<=MAX_NUM_ECHELLE_APERATURES; apNum++) {
        numLines = spectraData.dispersion[apNum-1].numLines;
        dPtr = &spectraData.dispersion[apNum-1];
        for (int i=0; i<numLines; i++) {
            for (int j=i+1; j<numLines; j++) {
                if (dPtr->lines[j].pixelPos < dPtr->lines[i].pixelPos) {
                    saveID = dPtr->lines[i];
                    dPtr->lines[i] = dPtr->lines[j];
                    dPtr->lines[j] = saveID;
                }
            }
        }
    }
}


void SpectraImageWindow::drawIDLineLabels() {

    int curApNum;
    DISPERSION *dPtr;
//    SPECTRA *sPtr;
    double x, peak;
    char Message[20];

    bool isPlottedvsWavelength = ui->PlotWavelengthRadioButton->isChecked();
    curApNum = GetApertureNum();
    ui->DataCustomPlot1->clearItems();
    ui->DataCustomPlot1->rescaleAxes();

    dPtr = &spectraData.dispersion[curApNum-1];

    peak = ui->DataCustomPlot1->yAxis->range().upper*0.95;
    for (int i=0; i<dPtr->numLines; i++) {
        if (isPlottedvsWavelength)
            x = dPtr->lines[i].fitWaveLength;
        else
            x = dPtr->lines[i].pixelPos;
        QCPItemText *textLabel = new QCPItemText(ui->DataCustomPlot1);
        textLabel->setPositionAlignment(Qt::AlignTop|Qt::AlignHCenter);
        textLabel->position->setType(QCPItemPosition::ptPlotCoords);
        textLabel->position->setCoords(x, peak);
        sprintf(Message, "%i", i+1);
        textLabel->setText(Message);
        textLabel->setFont(QFont(font().family(), 9)); // make font a bit smaller
        textLabel->setPen(QPen(Qt::black)); // show black border around text
    }

    ui->DataCustomPlot1->rescaleAxes();
    ui->DataCustomPlot1->replot();
}


void SpectraImageWindow::deleteAllLines() {

    int curApNum = GetApertureNum();
    DISPERSION *dPtr = &spectraData.dispersion[curApNum-1];
    dPtr->numLines = 0;
    for (int i=0; i<MAX_NUM_ID_LINES; i++) {
        dPtr->lines[i].fitWaveLength = -999.0;
        dPtr->lines[i].waveLength = -999.0;
        dPtr->lines[i].pixelPos = -999.0;
    }

    PlotCurrentGraph();
//    drawIDLineLabels();
}


void SpectraImageWindow::deleteAperture() {

    char Question[160];
    char Message[160];

    sprintf(Question, "Sure you want to delete aperture #%i?", apIndex);
    if (yesNoDialog == nullptr) {
        yesNoDialog = new YesNoDialog();
    }

    if (yesNoDialog->ShowTheDialog(Question) != YES) return;
    if ((apIndex <= 0) || (apIndex > MAX_NUM_ECHELLE_APERATURES)) {
        sprintf(Message, "*** Warning - Invalid aperture # to delete: #%i", apIndex);
        mainWindow->StatusPrint(Message);
        return;
    }

    if ((apIndex <= 0) || (apIndex > numPeaksFound)) {
         sprintf(Message, "*** Warning - Invalid aperture to delete: #%i", apIndex);
        mainWindow->StatusPrint(Message);
        return;
    }

    for (int iPeak=apIndex-1; iPeak<numPeaksFound-1; iPeak++) {
        peaksFoundX[iPeak] = peaksFoundX[iPeak+1];
        peaksFoundY[iPeak] = peaksFoundY[iPeak+1];
    }
    numPeaksFound--;

    // Mark new list of found aperature peaks on graph

    PlotCurrentGraph();
//    drawApPeakLabels();

}


void SpectraImageWindow::setApertureWidth() {

    mainWindow->StatusPrint("*** Info - This routine not implemented yet...");
}


void SpectraImageWindow::moveAperture() {

    mainWindow->StatusPrint("*** Info - This routine not implemented yet...");
}


void SpectraImageWindow::addAperture() {

    char Question[160], Message[160];
    int yMin, upperX, lowerX, xAtMax;

    sprintf(Question, "Sure you want to add an aperture here?");
    if (yesNoDialog == nullptr) {
        yesNoDialog = new YesNoDialog();
    }

    if (yesNoDialog->ShowTheDialog(Question) != YES) return;

    // Get selected position as new peak

    xAtMax = peaksFoundX[numPeaksFound] = selectedPos.x();
    peaksFoundY[numPeaksFound] = selectedPos.y();
    findMin(pixVals, xAtMax, fmin(30, numPixVals-xAtMax), &yMin, &upperX);
    findMin(pixVals, xAtMax, -fmin(30, xAtMax), &yMin, &lowerX);
    lowerXOffset[numPeaksFound] = xAtMax - lowerX;
    upperXOffset[numPeaksFound++] = upperX - xAtMax;

    // Sort peaks on x position

    sortApPeaks();

    // Re-draw peaks with new one

    PlotCurrentGraph();
//    drawApPeakLabels();

    sprintf(Message, "*** Info - Added aperture peak #%i, at %i, lower,upper: %i, %i", numPeaksFound,
            xAtMax, xAtMax - lowerX, upperX - xAtMax);
    mainWindow->StatusPrint(Message);
}

void SpectraImageWindow::drawApPeakLabels() {

    char Message[80];

    double labelOffset = 0.05*ui->DataCustomPlot1->axisRect(0)->axis(QCPAxis::atLeft, 0)->range().upper;
    ui->DataCustomPlot1->clearItems();
    for (int i=0; i<numPeaksFound; i++) {
        QCPItemText *textLabel = new QCPItemText(ui->DataCustomPlot1);
        textLabel->setPositionAlignment(Qt::AlignTop|Qt::AlignHCenter);
        textLabel->position->setType(QCPItemPosition::ptPlotCoords);
        textLabel->position->setCoords(peaksFoundX[i], peaksFoundY[i]+labelOffset); // place position at center/top of axis rect
        sprintf(Message, "%i", i+1);
        textLabel->setText(Message);
        textLabel->setFont(QFont(font().family(), 9)); // make font a bit smaller
        textLabel->setPen(QPen(Qt::black)); // show black border around text
    }

    ui->DataCustomPlot1->rescaleAxes();
    ui->DataCustomPlot1->replot();

}


void SpectraImageWindow::sortApPeaks() {

    // Sort aperature peaks by x position

    for (int i=0; i<numPeaksFound; i++) {
        for (int j=i+1; j<numPeaksFound; j++) {
            if (peaksFoundX[j] < peaksFoundX[i]) {
                int saveX = peaksFoundX[i];
                int saveY = peaksFoundY[i];
                int saveLowerXOffset = lowerXOffset[i];
                int saveUpperXOffset = upperXOffset[i];
                peaksFoundX[i] = peaksFoundX[j];
                peaksFoundY[i] = peaksFoundY[j];
                lowerXOffset[i] = lowerXOffset[j];
                upperXOffset[i] = upperXOffset[j];
                peaksFoundX[j] = saveX;
                peaksFoundY[j] = saveY;
                lowerXOffset[j] = saveLowerXOffset;
                upperXOffset[j] = saveUpperXOffset;
            }
        }
    }

}


void SpectraImageWindow::deleteAllAps() {

    mainWindow->StatusPrint("*** Info - This routine not implemented yet...");
}


void SpectraImageWindow::SetScrollAreaSize(int width, int height) {

    ui->ImageScrollAreaWidgetContents->resize(width, height);
}


void SpectraImageWindow::on_CloseButton_clicked() {

    hide();
}


void SpectraImageWindow::ShowThisWindow() {

    ui->ImageImageArea->SetWhichWindow(SPECTRAIMAGEWINDOW);
    this->show();
}


void SpectraImageWindow::HideThisWindow() {

    this->hide();
}


void SpectraImageWindow::SetDisplayBgnd(int background) {

    ui->DisplayBgndSpinBox->setValue(background);
}

void SpectraImageWindow::SetDisplayGamma(double gamma) {

    ui->DisplayGammaSpinBox->setValue(gamma);
}


void SpectraImageWindow::SetDisplayRange(int range) {

    ui->DisplayRangeSpinBox->setValue(range);
}


void SpectraImageWindow::GetDisplayBngd(int *background) {

    *background = ui->DisplayBgndSpinBox->value();
}


void SpectraImageWindow::GetDisplayRange(int *range) {

    *range = ui->DisplayRangeSpinBox->value();
}


void SpectraImageWindow::GetDisplayGamma(double *value) {

    *value = ui->DisplayGammaSpinBox->value();
}


void SpectraImageWindow::SetImageMin(const char *text) {

    ui->CurrentImageMinLabel->setText(text);
}


void SpectraImageWindow::SetImageMax(const char *text) {

    ui->CurrentImageMaxLabel->setText(text);
}


void SpectraImageWindow::SetImageAve(const char *text) {

    ui->CurrentImageAveLabel->setText(text);
}

void SpectraImageWindow::SetImage(QImage *imagePtr) {

    ui->ImageImageArea->setImage(imagePtr);

    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->ImageScrollArea->width()-14;
    int imageWidth = Image->width();

    if (ui->ScaleToFitCheckBox->isChecked()) {
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = -1.0; // keep current zoom factor
        x = y = -1;
    }

    ui->ImageImageArea->zoomImage(zoomFactor, x, y);
}


void SpectraImageWindow::on_FitGaussianButton_clicked() {

}

void SpectraImageWindow::on_ExtractApButton_clicked() {

    // Check if calibration image or object image

    if (spectraSettings.isCalContinuousImage || spectraSettings.isObjectImage) {

        if (spectraSettings.Echelle) {
            ExtractEchelleContAp();
        } else {
            ExtractAp();
        }
    } else if (spectraSettings.isCalBrightLineImage) {
        if (spectraSettings.Echelle) {
            ExtractEchelleBLAp();
        } else {
            ExtractAp();
        }
    }

}

bool SpectraImageWindow::ExtractEchelleBLAp() {

    char Message[160];

    FRAME *framePtr = &ccd->Image.light_frame;
    int width = framePtr->w;
//    int height = framePtr->h;

    // Extract bright line spectra using continuous aperture data

    for (int iAp=0; iAp<MAX_NUM_ECHELLE_APERATURES; iAp++) {

        // Get continuous aperture data

        APERTURE *aPtr;
        if (spectraData.objectAps[iAp].numPoints > 0) {
            aPtr = &spectraData.objectAps[iAp];
        } else if (spectraData.calContAps[iAp].numPoints > 0) {
            aPtr = &spectraData.calContAps[iAp];
        } else {
            sprintf(Message, "*** Warning - No aperture data for BL aperature #%d, skipping...", iAp);
            mainWindow->StatusPrint(Message);
            continue;
        }

        // Extract spectra using this fitted aperture

        int col;
        for (int i=0; i<aPtr->numPoints; i++) {
            int minRow = fmax(aPtr->fit[i].pixelPos - spectraSettings.defaultApWidth, 0.0);
            int maxRow = fmin(aPtr->fit[i].pixelPos + spectraSettings.defaultApWidth, width);
            double sum;
            sum = 0.0;
            col = aPtr->fit[i].x;
            int shift;
            shift = -spectraSettings.defaultApWidth/2;
            for (int row=minRow; row<=maxRow; row++) {
                sum += double(framePtr->frame[(row)*framePtr->w+col+shift]);
                shift++;
            }
            spectraData.calBLSpectra[iAp].points[i].y = sum;
            spectraData.calBLSpectra[iAp].points[i].x = col;
            spectraData.calBLSpectra[iAp].points[i].ySigma = sqrt(fmax(sum,1.0));
        }
        spectraData.calBLSpectra[iAp].numPoints = aPtr->numPoints;
    }

    // Plot extracted spectra

    InitSpectraGraphs();
    SetGraphType(SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA);
    SetApertureNum(1);
    PlotCurrentGraph();

    return false;
}


bool SpectraImageWindow::ExtractEchelleContAp() {

    char Message[240];

    // Get image info

    FRAME *framePtr = &ccd->Image.light_frame;
    int width = framePtr->w;
    int height = framePtr->h;

    // Check if we have found peaks in the echelle spectra image

    if (numPeaksFound <= 0) {
        mainWindow->StatusPrint("*** Warning - Can't extract aperatures, must find them first");
        return false;
    }    

    // Trace out aperatures along dispersion axis (which is generally curved)

    for (int iAp=0; iAp<numPeaksFound; iAp++) {

        APERTURE *aPtr;
        if (spectraSettings.isObjectImage) {
            aPtr = &spectraData.objectAps[iAp];
        } else if (spectraSettings.isCalContinuousImage) {
            aPtr = &spectraData.calContAps[iAp];
        } else
            return false;

        // Find pixval weighted average of aperature perpendicular to disp axis along disp axis

        double sumWgts, sum, pixVal;

        // Disperson along rows

        if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {
            int maxDel = fmax(XCenter, width-XCenter);
            int col, prevPos, minRow, maxRow, numApPts;
            double minSumWgts = 0.0;
            for (int iDel=0; iDel<maxDel; iDel++) {

                // Delta to the left of "center"

                col = XCenter - iDel;
                if (col >= 0) {
                    if (iDel == 0) {
                        prevPos = peaksFoundX[iAp];
                    } else {
                        prevPos = aPtr->points[col+1].pixelPos;
                    }
//                    minRow = prevPos - lowerXOffset[iAp];
//                    maxRow = prevPos + upperXOffset[iAp];
                    minRow = prevPos - spectraSettings.defaultApWidth;
                    maxRow = prevPos + spectraSettings.defaultApWidth;
                    if (minRow < 0) minRow = 0;
                    if (maxRow > height) maxRow = height;
                    sumWgts = sum = 0.0;
                    for (int row=minRow; row<maxRow; row++) {
                        pixVal = double(framePtr->frame[(row)*framePtr->w+col]);
                        sumWgts += pixVal;
                        sum += pixVal*row;
                    }
                    if (sumWgts > minSumWgts) {
                        aPtr->points[col].pixelPos = sum/sumWgts;
                        aPtr->points[col].sigma = spectraSettings.defaultApWidth/2.0;
                        aPtr->points[col].x = col;
                    } else {
                        aPtr->points[col].pixelPos = -999.0;
                        aPtr->points[col].sigma = -999.0;
                        aPtr->points[col].x = col;
                    }
                }

                // Delta to the right of "center"

                col = XCenter + iDel;
                if (col < width) {
                    if (iDel == 0) {
                        prevPos = peaksFoundX[iAp];
                    } else {
                        prevPos = aPtr->points[col-1].pixelPos;
                    }
//                    minRow = prevPos - lowerXOffset[iAp];
//                    maxRow = prevPos + upperXOffset[iAp];
                    minRow = prevPos - spectraSettings.defaultApWidth;
                    maxRow = prevPos + spectraSettings.defaultApWidth;
                    if (minRow < 0) minRow = 0;
                    if (maxRow > height) maxRow = height;
                    sumWgts = sum = 0.0;
                    for (int row=minRow; row<maxRow; row++) {
                        pixVal = double(framePtr->frame[(row)*framePtr->w+col]);
                        sumWgts += pixVal;
                        sum += pixVal*row;
                    }
                    if (sumWgts > minSumWgts) {
                        aPtr->points[col].pixelPos = sum/sumWgts;
                        aPtr->points[col].sigma = spectraSettings.defaultApWidth/2.0;
                        aPtr->points[col].x = col;
                    } else {
                        aPtr->points[col].pixelPos = -999.0;
                        aPtr->points[col].sigma = -999.0;
                        aPtr->points[col].x = col;
                    }
                    if (iDel == 0)
                        minSumWgts = (maxRow-minRow)*0.1*ui->DisplayBgndSpinBox->value();
                        //minSumWgts = fmin(0.05*sumWgts, (maxRow-minRow)*0.1*ui->DisplayBgndSpinBox->value());
                }
            }
            numApPts = 0;
            for (int i=0; i<width; i++) {
                if (aPtr->points[i].sigma > 0.0) {
                    aPtr->points[numApPts++] = aPtr->points[i];
                }
            }
            aPtr->numPoints = numApPts;
        } else {
            mainWindow->StatusPrint("*** FATAL - Dispersion along columns not implemented yet...");
            return false;
        }

        // Fit this aperature's data

        double x[MAX_NUM_AP_POINTS], y[MAX_NUM_AP_POINTS], sigmas[MAX_NUM_AP_POINTS];
        for (int i=0; i<aPtr->numPoints; i++) {
            y[i] = aPtr->points[i].pixelPos;
            x[i] = aPtr->points[i].x;
            sigmas[i] = aPtr->points[i].sigma;
        }
        if (aPtr->numPoints < 15) {
            mainWindow->StatusPrint("*** Warning - Not enough aperture points to do fit. Aborting...");
            return false;
        }

        double ySmooth[MAX_NUM_AP_POINTS];
        double chiSq = doSplineFit(x, y, sigmas, aPtr->numPoints, ySmooth);
//        if (chiSq > 10000) {
//            mainWindow->StatusPrint("*** Warning - Fit to aperture data failed. Aborted.");
//            return false;
//        }
        mainWindow->StatusPrint("*** Info - Spline fit (smoothing) results:\n");
        sprintf(Message, " ChiSq = %lf, nPts %i = ", chiSq, aPtr->numPoints);
        mainWindow->StatusPrint(Message);

        for (int i=0; i<aPtr->numPoints; i++) {
            aPtr->fit[i].pixelPos = ySmooth[i];
            aPtr->fit[i].x = x[i];
            aPtr->fit[i].sigma = 0.0;
        }

        // Extract spectra using this fitted aperture

        for (int i=0; i<aPtr->numPoints; i++) {
            int minRow = fmax(aPtr->fit[i].pixelPos-lowerXOffset[iAp], 0.0);
            int maxRow = fmin(aPtr->fit[i].pixelPos+upperXOffset[iAp], height);
            double sum;
            sum = 0.0;
            int shift;
            shift = - lowerXOffset[iAp]/2;
            int col = aPtr->fit[i].x;
            for (int row=minRow; row<=maxRow; row++) {
                pixVal = double(framePtr->frame[(row)*framePtr->w+col+shift]);
                shift++;
                sum += pixVal;
            }
            if (spectraSettings.isObjectImage) {
                spectraData.objectSpectra[iAp].points[i].y = sum;
                spectraData.objectSpectra[iAp].points[i].x = col;
                spectraData.objectSpectra[iAp].points[i].ySigma = sqrt(fmax(sum,1.0));
            } else if (spectraSettings.isCalContinuousImage) {
                spectraData.calContSpectra[iAp].points[i].y = sum;
                spectraData.calContSpectra[iAp].points[i].x = col;
                spectraData.calContSpectra[iAp].points[i].ySigma = sqrt(fmax(sum,1.0));
            }
        }
        if (spectraSettings.isObjectImage)
            spectraData.objectSpectra[iAp].numPoints = aPtr->numPoints;
        else if (spectraSettings.isCalContinuousImage)
            spectraData.calContSpectra[iAp].numPoints = aPtr->numPoints;
    }

    SetApertureNum(1);
    if (spectraSettings.isObjectImage)
        SetGraphType(SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA);
    else if (spectraSettings.isCalContinuousImage) {
        SetGraphType(SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA);
    } else {
        SetGraphType(SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA);
    }

    PlotCurrentGraph();

    return false;
}


bool SpectraImageWindow::ExtractAp() {
    return false;
}


void SpectraImageWindow::on_SpectraSettingsButton_clicked() {

    if (spectraSettingsDialog == nullptr) {
        spectraSettingsDialog = new SpectraSettingsDialog();
    }

    spectraSettingsDialog->ShowTheDialog();
}


void SpectraImageWindow::on_FitDispersionButton_clicked()
{

}


void SpectraImageWindow::on_IDLineButton_clicked()
{

}


void SpectraImageWindow::ClearSeries() {

    ui->DataCustomPlot1->graph(0)->data()->clear();
    ui->DataCustomPlot1->graph(1)->data()->clear();
}


void SpectraImageWindow::SetXAxisLabel(const char *label) {

    ui->DataCustomPlot1->xAxis->setLabel(label);
}


void SpectraImageWindow::SetYAxisLabel(const char *label) {

    ui->DataCustomPlot1->yAxis->setLabel(label);
}


void SpectraImageWindow::SetDataSeriesName(const char *name) {

    ui->DataCustomPlot1->graph(0)->setName(name);
}


void SpectraImageWindow::SetFitSeriesName(const char *name) {

    ui->DataCustomPlot1->graph(1)->setName(name);
}


void SpectraImageWindow::SetGraphType(int type) {

    ui->GraphTypeComboBox->setCurrentIndex(type);
}


int SpectraImageWindow::GetGraphType() {

    int type = ui->GraphTypeComboBox->currentIndex();
    return type;
}


void SpectraImageWindow::SetApertureNum(int apNum) {

    ui->ApertureNumSpinBox->setValue(apNum);
}


int SpectraImageWindow::GetApertureNum() {

    return ui->ApertureNumSpinBox->value();
}


void SpectraImageWindow::SetTitle(const char *title) {

    if (Title != nullptr) {
        Title->setText(title);
    } else {
        Title = new QCPTextElement(ui->DataCustomPlot1, title, QFont("sans", 12, QFont::Bold));
        if (ui->DataCustomPlot1->plotLayout()->rowCount() == 1) {
            ui->DataCustomPlot1->plotLayout()->insertRow(0);
            ui->DataCustomPlot1->plotLayout()->addElement(0, 0, Title);
        }
    }
}


void SpectraImageWindow::PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light) {

    if (ui->FlipVerticalCheckBox->isChecked())
        *frameY = pictY;
    else
        *frameY = light->h - pictY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *frameX = light->w - pictX;
    else
        *frameX = pictX;
}


void SpectraImageWindow::FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light) {

    if (ui->FlipVerticalCheckBox->isChecked())
        *pictY = frameY;
    else
        *pictY = light->h - frameY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *pictX = light->w - frameX;
    else
        *pictX = frameX;

}


void SpectraImageWindow::SetPixelX(const char *text) {

    ui->CurrentPixelXLabel->setText(text);
}


void SpectraImageWindow::SetPixelY(const char *text) {

    ui->CurrentPixelYLabel->setText(text);
}


void SpectraImageWindow::SetPixelValue(const char *text) {

    ui->CurrentPixelValueLabel->setText(text);
}

void SpectraImageWindow::SetXAxisRange(double xMin, double xMax) {

    ui->DataCustomPlot1->xAxis->setRange(xMin, xMax);
}


void SpectraImageWindow::SetYAxisRange(double yMin, double yMax) {

    ui->DataCustomPlot1->yAxis->setRange(yMin, yMax);
}


void SpectraImageWindow::ResetRanges() {

    ui->DataCustomPlot1->xAxis->setRange(dataXMin, dataXMax);
}


void SpectraImageWindow::UpdateChart() {

    ui->DataCustomPlot1->replot();
}


void SpectraImageWindow::SetChiSq(const char *text) {

    ui->ChiSqLabel->setText(text);
}


void SpectraImageWindow::ClearDataSeries() {

}


void SpectraImageWindow::ClearFitSeries() {

}


void SpectraImageWindow::on_ExposeButton_clicked() {

    ExposeSingleFrame(SPECTRAIMAGEWINDOW);
}


void SpectraImageWindow::SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom) {

    int viewPortWidth, viewPortHeight;
    int maxScrollX, maxScrollY, scrollXPos, scrollYPos;
    viewPortWidth = ui->ImageScrollArea->width();
    viewPortHeight = ui->ImageScrollArea->height();
    maxScrollX = imageWidth - viewPortWidth;
    maxScrollY = imageHeight - viewPortHeight;

    // if x or y < 0, use saved position

    if ((x < 0) || (y < 0)) {
        x = savedScrollXPos;
        y = savedScrollYPos;
    } else {
        savedScrollXPos = x;
        savedScrollYPos = y;
    }

    if (maxScrollX > 0) {
        scrollXPos = x/curZoom-viewPortWidth/2;
//        scrollXPos = (curZoom-1.0) * x + ui->scrollArea->horizontalScrollBar()->value();
        scrollXPos = qMin(scrollXPos, maxScrollX);
        scrollXPos = qMax(0, scrollXPos);
        ui->ImageScrollArea->horizontalScrollBar()->setValue(scrollXPos);
    } else {
        ui->ImageScrollArea->horizontalScrollBar()->setValue(0);
    }

    if (maxScrollY > 0) {
        scrollYPos = (imageHeight-y/curZoom)-viewPortHeight/2;
//        scrollYPos = (curZoom-1.0) * (imageHeight-y) + ui->scrollArea->verticalScrollBar()->value();
        scrollYPos = qMin(scrollYPos, maxScrollY);
        scrollYPos = qMax(0, scrollYPos);
        ui->ImageScrollArea->verticalScrollBar()->setValue(scrollYPos);
    } else {
        ui->ImageScrollArea->verticalScrollBar()->setValue(0);
    }
}


//void CurrentImageWindow::on_DebugButton_clicked() {

//    char Message[500];
//    int scrollHPos = ui->scrollArea->horizontalScrollBar()->value();
//    int scrollVPos = ui->scrollArea->verticalScrollBar()->value();
//    sprintf(Message, "*** DEBUG - scrollPos: (%i,%i)", scrollHPos, scrollVPos);
//    mainWindow->StatusPrint(Message);
//}

bool SpectraImageWindow::isROIOn() {

    return ROIOn;
}

void SpectraImageWindow::on_ScaleToFitCheckBox_clicked()
{
    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->ImageScrollArea->width()-14;
    int imageWidth = Image->width();

    bool checked = ui->ScaleToFitCheckBox->isChecked();
    if (checked) {
        prevZoom = ui->ImageImageArea->GetCurrentZoom();
        prevScrollXPos = (ui->ImageScrollArea->horizontalScrollBar()->value() + ui->ImageScrollArea->width()/2)*prevZoom;
        prevScrollYPos = (Image->height() - ui->ImageScrollArea->verticalScrollBar()->value() - ui->ImageScrollArea->height()/2)*prevZoom;
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = prevZoom;
        x = prevScrollXPos;
        y = prevScrollYPos;
    }

    ui->ImageImageArea->zoomImage(zoomFactor, x, y);

}



void SpectraImageWindow::on_FindApButton_clicked() {

    // Find aperatures for echelle or single aperature for non-echelle

    if (spectraSettings.Echelle) {
        FindEchelleAps();
    } else {
        FindAp();
    }

}

bool SpectraImageWindow::FindEchelleAps() {

    char Message[200];
    int width, height;

    // Get image info

    FRAME *framePtr = &ccd->Image.light_frame;
    width = framePtr->w;
    height = framePtr->h;

    // Ask user for some info if object or continuous image

    XCenter = YCenter = 0;
    if (queryIDialog == nullptr) {
        queryIDialog = new QueryiDialog();
    }
    if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {
        XCenter = width/2;
        if (! queryIDialog->QueryI("Please enter the aperature's middle column #: ", &XCenter, "", 0, width))
            return false;
    } else if (spectraSettings.DispAxis == DISPERSION_ALONG_COL) {
        YCenter = height/2;
        if (! queryIDialog->QueryI("Please enter the aperature's middle row #: ", &YCenter, "", 0, height))
            return false;
    } else {
        sprintf(Message, "*** Warning - Invalid DispAxis value: %i", spectraSettings.DispAxis);
        mainWindow->StatusPrint(Message);
        return false;
    }

    // Display a plot of pixel data perpendicular to disperson axis (crosssection of aperatures)

    SetGraphType(SPECTRAWINDOW_GRAPHTYPE_APPEAKS);
    PlotCurrentGraph();

    // Auto find aperatures

        // Find aperature by selecting max, mark region as used, then find next max

    bool FoundNewMax = false;
    bool Used[MAX_NUM_SPECTRA_FIT_POINTS]={false};
    int numFound=0;
    int numPoints = ui->DataCustomPlot1->graph(0)->data()->size();
    int maxY, xAtMax;
    do {
        FoundNewMax = false;
        maxY = -999;
        xAtMax = 0;
        for (int i=0; i<numPoints; i++) {
            if (! Used[i]) {
                if (ui->DataCustomPlot1->graph(0)->data()->at(i)->value > maxY) {
                    maxY = ui->DataCustomPlot1->graph(0)->data()->at(i)->value;
                    xAtMax = ui->DataCustomPlot1->graph(0)->data()->at(i)->key;
                }
            }
        }

        if (maxY > spectraSettings.minPeakAp) {
            peaksFoundY[numFound] = maxY;
            peaksFoundX[numFound] = xAtMax;
            int xLower=0, xUpper=0, yMin=0;
            bool lowerFound, upperFound;
            upperFound = findMin(pixVals, xAtMax, fmin(30, width-xAtMax), &yMin, &xUpper);
            lowerFound = findMin(pixVals, xAtMax, -fmin(30, xAtMax), &yMin, &xLower);

            if ((! upperFound) || (! lowerFound)) {
                sprintf(Message, "*** FATAL - Failed to find half maxs for peak at: %i...", xAtMax);
                mainWindow->StatusPrint(Message);
                return false;
            }
            for (int i=xLower; i<=xUpper; i++) {
                Used[i] = true;
            }
            lowerXOffset[numFound] = xAtMax - xLower;
            upperXOffset[numFound++] = xUpper - xAtMax;
            FoundNewMax = true;
            sprintf(Message, "*** Info - For peak #%d, at %i, low, high=%i, %i", xAtMax, numFound, xLower, xUpper);
            mainWindow->StatusPrint(Message);
        }

    } while ((FoundNewMax) && (numFound < MAX_NUM_ECHELLE_APERATURES));

    numPeaksFound = numFound;

    // Sort aperture peaks on x position

    sortApPeaks();

    SetGraphType(SPECTRAWINDOW_GRAPHTYPE_APPEAKS);
    PlotCurrentGraph();

    return true;
}

bool SpectraImageWindow::findMin(int *list, int start, int length, int *min, int *iAtMin) {

    *min = spectraSettings.minPeakAp;
    if (length > 0) {
        for (int i=start; i<start+length; i++)
            if (list[i] < *min) {
                *min = list[i];
                *iAtMin = i;
                return true;
            }
    } else {
        for (int i=start+length; i<start; i++) {
            if (list[i] < *min) {
                *min = list[i];
                *iAtMin = i;
                return true;
            }
        }
    }

    return false;
}

bool SpectraImageWindow::FindAp() {

  return false;
}


void SpectraImageWindow::on_DisplayBgndSpinBox_valueChanged(int arg1) {

    if (arg1 >= 0)
        UpdateSpectraImage();
}


void SpectraImageWindow::on_DisplayRangeSpinBox_valueChanged(int arg1) {

    if (arg1 >= 0)
        UpdateSpectraImage();
}


void SpectraImageWindow::on_DisplayGammaSpinBox_valueChanged(double arg1) {

    if (arg1 >= 0)
        UpdateSpectraImage();
}


void SpectraImageWindow::InitFindApGraphs() {

    // Delete any previously defined structures

    ui->DataCustomPlot1->clearGraphs();
    ui->DataCustomPlot1->clearItems();
//    Title = nullptr;

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);

    ui->DataCustomPlot1->addGraph();
    ui->DataCustomPlot1->graph(0)->setPen(QPen(Color[0]));
//    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

//    ui->DataCustomPlot1->legend->setVisible(true);
//    ui->DataCustomPlot1->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot1->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot1->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot1->xAxis->setNumberFormat("f");
    ui->DataCustomPlot1->xAxis->setNumberPrecision(0);
    ui->DataCustomPlot1->xAxis->moveRange(-10);
    ui->DataCustomPlot1->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot1->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot1->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables | QCP::iSelectItems);


//    errorBars = new QCPErrorBars(ui->DataCustomPlot1->xAxis, ui->DataCustomPlot1->yAxis);
//    errorBars->removeFromLegend();
//    errorBars->setAntialiased(false);
//    errorBars->setDataPlottable(ui->DataCustomPlot1->graph(0));
//    errorBars->setPen(QPen(QColor(180,180,180)));
}


void SpectraImageWindow::InitFitApGraphs() {

    // Delete any previously defined structures

    ui->DataCustomPlot1->clearGraphs();
    ui->DataCustomPlot1->clearItems();
//    Title = nullptr;

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);

    ui->DataCustomPlot1->addGraph();
    ui->DataCustomPlot1->graph(0)->setPen(QPen(Color[0]));
    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
//    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::LineStyle::lsLine);
//    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot1->addGraph();
    ui->DataCustomPlot1->graph(1)->setPen(QPen(Color[1]));
//    ui->DataCustomPlot1->graph(1)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot1->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->DataCustomPlot1->graph(1)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot1->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));


    ui->DataCustomPlot1->legend->setVisible(true);
    ui->DataCustomPlot1->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot1->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot1->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot1->xAxis->setNumberFormat("f");
    ui->DataCustomPlot1->xAxis->setNumberPrecision(0);
    ui->DataCustomPlot1->xAxis->moveRange(-10);
    ui->DataCustomPlot1->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot1->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot1->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);


    apErrorBars = new QCPErrorBars(ui->DataCustomPlot1->xAxis, ui->DataCustomPlot1->yAxis);
    apErrorBars->removeFromLegend();
    apErrorBars->setAntialiased(false);
    apErrorBars->setDataPlottable(ui->DataCustomPlot1->graph(0));
    apErrorBars->setPen(QPen(QColor(180,180,180)));
}


void SpectraImageWindow::InitSpectraGraphs() {

    // Delete any previously defined structures

    ui->DataCustomPlot1->clearGraphs();
    ui->DataCustomPlot1->clearItems();
//    Title = nullptr;

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);
    Color[1] = QColor(Qt::GlobalColor::green);

    ui->DataCustomPlot1->addGraph();
    ui->DataCustomPlot1->graph(0)->setPen(QPen(Color[0]));
//    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->DataCustomPlot1->graph(0)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot1->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[0], Color[0], 4));

    ui->DataCustomPlot1->addGraph();
    ui->DataCustomPlot1->graph(1)->setPen(QPen(Color[1]));
//    ui->DataCustomPlot1->graph(1)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot1->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
    ui->DataCustomPlot1->graph(1)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot1->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

//    ui->DataCustomPlot1->legend->setVisible(true);
//    ui->DataCustomPlot1->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot1->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot1->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot1->xAxis->setNumberFormat("f");
    ui->DataCustomPlot1->xAxis->setNumberPrecision(0);
    ui->DataCustomPlot1->xAxis->moveRange(-10);
    ui->DataCustomPlot1->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot1->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot1->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);


    spErrorBars = new QCPErrorBars(ui->DataCustomPlot1->xAxis, ui->DataCustomPlot1->yAxis);
    spErrorBars->removeFromLegend();
    spErrorBars->setAntialiased(false);
    spErrorBars->setDataPlottable(ui->DataCustomPlot1->graph(0));
    spErrorBars->setPen(QPen(QColor(180,180,180)));
}

void SpectraImageWindow::InitDispersionGraphs() {

    // Delete any previously defined structures

    ui->DataCustomPlot2->clearGraphs();
    ui->DataCustomPlot2->clearItems();

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);

    ui->DataCustomPlot2->addGraph();
    ui->DataCustomPlot2->graph(0)->setPen(QPen(Color[0]));
    ui->DataCustomPlot2->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->DataCustomPlot2->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
//    ui->DataCustomPlot2->graph(0)->setLineStyle(QCPGraph::LineStyle::lsLine);
//    ui->DataCustomPlot2->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot2->addGraph();
    ui->DataCustomPlot2->graph(1)->setPen(QPen(Color[1]));
//    ui->DataCustomPlot2->graph(1)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot2->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[1], Color[1], 4));
    ui->DataCustomPlot2->graph(1)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot2->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot2->legend->setVisible(true);
    ui->DataCustomPlot2->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot2->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot2->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot2->xAxis->setNumberFormat("f");
    ui->DataCustomPlot2->xAxis->setNumberPrecision(0);
    ui->DataCustomPlot2->xAxis->moveRange(-10);
    ui->DataCustomPlot2->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot2->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot2->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);


    diErrorBars = new QCPErrorBars(ui->DataCustomPlot2->xAxis, ui->DataCustomPlot1->yAxis);
    diErrorBars->removeFromLegend();
    diErrorBars->setAntialiased(false);
    diErrorBars->setDataPlottable(ui->DataCustomPlot2->graph(0));
    diErrorBars->setPen(QPen(QColor(180,180,180)));
}


void SpectraImageWindow::InitDataResidualsGraphs() {

    // Delete any previously defined structures

    ui->DataCustomPlot3->clearGraphs();
    ui->DataCustomPlot3->clearItems();

    // Define new graph structures

    QColor Color[2];
    Color[0] = QColor(Qt::GlobalColor::blue);

    ui->DataCustomPlot3->addGraph();
    ui->DataCustomPlot3->graph(0)->setPen(QPen(Color[0]));
    ui->DataCustomPlot3->graph(0)->setLineStyle(QCPGraph::lsNone);
    ui->DataCustomPlot3->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[0], Color[0], 4));
//    ui->DataCustomPlot3->graph(0)->setLineStyle(QCPGraph::LineStyle::lsLine);
//    ui->DataCustomPlot3->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot3->addGraph();
    ui->DataCustomPlot3->graph(1)->setPen(QPen(Color[1]));
//    ui->DataCustomPlot3->graph(1)->setLineStyle(QCPGraph::lsNone);
//    ui->DataCustomPlot3->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle, Color[1], Color[1], 4));
    ui->DataCustomPlot3->graph(1)->setLineStyle(QCPGraph::LineStyle::lsLine);
    ui->DataCustomPlot3->graph(1)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssNone, Color[1], Color[1], 4));

    ui->DataCustomPlot3->legend->setVisible(true);
    ui->DataCustomPlot3->legend->setFont(QFont("Helvetica",9));
    ui->DataCustomPlot3->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    ui->DataCustomPlot3->xAxis->ticker()->setTickCount(9);
    ui->DataCustomPlot3->xAxis->setNumberFormat("f");
    ui->DataCustomPlot3->xAxis->setNumberPrecision(0);
    ui->DataCustomPlot3->xAxis->moveRange(-10);
    ui->DataCustomPlot3->xAxis->setTickLabelRotation(30.0);

    // make top right axes clones of bottom left axes. Looks prettier:

    ui->DataCustomPlot3->axisRect()->setupFullAxesBox();
    ui->DataCustomPlot3->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectAxes |
                                QCP::iSelectLegend | QCP::iSelectPlottables);


//    diErrorBars = new QCPErrorBars(ui->DataCustomPlot2->xAxis, ui->DataCustomPlot1->yAxis);
//    diErrorBars->removeFromLegend();
//    diErrorBars->setAntialiased(false);
//    diErrorBars->setDataPlottable(ui->DataCustomPlot2->graph(0));
//    diErrorBars->setPen(QPen(QColor(180,180,180)));
}



void SpectraImageWindow::AddGraphPoint2(double x, double y, double yErr, int whichGraph) {

    ui->DataCustomPlot2->graph(whichGraph)->addData(x, y);
    if ((whichGraph == 0) && (yErr > 0.0)) {
        diErrorBars->addData(yErr);
    }

}


void SpectraImageWindow::AddGraphPoint3(double x, double y, double yErr, int whichGraph) {

    ui->DataCustomPlot3->graph(whichGraph)->addData(x, y);
    if ((whichGraph == 0) && (yErr > 0.0)) {
//        diErrorBars->addData(yErr);
    }

}


void SpectraImageWindow::AddGraphPoint1(double x, double y, double yErr, int whichGraph) {

    ui->DataCustomPlot1->graph(whichGraph)->addData(x, y);
    if ((whichGraph == 0) && (yErr > 0.0)) {
        int graphType = GetGraphType();
        if ((graphType == SPECTRAWINDOW_GRAPHTYPE_OBJAPS) || (graphType == SPECTRAWINDOW_GRAPHTYPE_OBJAPS))
            apErrorBars->addData(yErr);
        else if ((graphType == SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA) ||
                 (graphType == SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA) ||
                 (graphType == SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA)) {
//            spErrorBars->addData(yErr);
        }
    }
//    ui->DataCustomPlot1->rescaleAxes();
//    ui->DataCustomPlot1->replot();

}


void SpectraImageWindow::on_savePushButton_clicked() {

    char fileName[200], *cptr, Message[300];
    FILE *fptr;
    APERTURE *aPtr;
    SPECTRA *sPtr;
    DISPERSION *dPtr;

    // Save current graph data/results

        // Get file name of current image or ask for one

    strncpy(fileName, ccd->Image.FileName, sizeof(fileName));
    cptr = strchr(fileName, '.');
    if (cptr == nullptr) {
        sprintf(Message, "*** Warning - Image doesn't have a valid filename yet. Please enter one or cancel.");
        mainWindow->StatusPrint(Message);

        // Ask user for file name of image file

        QFileDialog dialog(this, "Open File");
        QString FileName = QFileDialog::getOpenFileName(this, "Open File", DEFAULT_IMAGE_DIRECTORY, "Images (*.fits)");

        QByteArray ba = FileName.toLocal8Bit();
        strncpy(fileName, ba.data(), sizeof(fileName));
        cptr = strchr(fileName, '.');
        if (cptr == nullptr) return;
    }


    int graphType = GetGraphType();
    switch(graphType) {

        case SPECTRAWINDOW_GRAPHTYPE_APPEAKS: // Save aperture peaks (along aperature centers)

            strncpy(cptr, "_pk.dat", 8);
            fptr = fopen(fileName, "w");
            if (fptr == nullptr) {
                sprintf(Message, "*** Fatal - Can't open file %s for writing.", fileName);
                return;
            }
            fprintf(fptr, "Peak #, Peak X, Peak Y, Peak Lower, Peak Upper\n");
            for (int i=0; i<numPeaksFound; i++) {
                fprintf(fptr, "%i %i %i %i %i\n", i, peaksFoundX[i], peaksFoundY[i], lowerXOffset[i], upperXOffset[i]);
            }
            fclose(fptr);
            fptr = nullptr;
            break;

        case SPECTRAWINDOW_GRAPHTYPE_CALAPS:  // Save aperture trace data & spectra data
        case SPECTRAWINDOW_GRAPHTYPE_OBJAPS:

            strncpy(cptr, "_ap.dat", 8);
            fptr = fopen(fileName, "w");
            if (fptr == nullptr) {
                sprintf(Message, "*** Fatal - Can't open file %s for writing.", fileName);
                return;
            }
            for (int iAp=0; iAp<MAX_NUM_ECHELLE_APERATURES; iAp++) {
                if (graphType == SPECTRAWINDOW_GRAPHTYPE_OBJAPS)
                    aPtr = &spectraData.objectAps[iAp];
                else
                    aPtr = &spectraData.calContAps[iAp];
                if (aPtr->numPoints <= 0) continue;
                fprintf(fptr, "Ap #, # of Ap points\n");
                fprintf(fptr, "   %i, %i\n", iAp+1, aPtr->numPoints);
                fprintf(fptr, "X, Y, Ysigma\n");
                for (int i=0; i<aPtr->numPoints; i++) {
                    if (aPtr->points[i].sigma > 0)
                        fprintf(fptr, "%.2lf %.2lf %.2lf\n", aPtr->points[i].x, aPtr->points[i].pixelPos, aPtr->points[i].sigma);
                }
                fprintf(fptr, "fitX, fitY, fitYsigma\n");
                for (int i=0; i<aPtr->numPoints; i++) {
                    if (aPtr->points[i].sigma > 0)
                        fprintf(fptr, "%.2lf %.2lf %.2lf\n", aPtr->fit[i].x, aPtr->fit[i].pixelPos, aPtr->fit[i].sigma);
                }
            }
            fclose(fptr);
            fptr = nullptr;
            break;

        case SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA:
        case SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA:
        case SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA:

            strncpy(cptr, "_sp.dat", 8);
            fptr = fopen(fileName, "w");
            if (fptr == nullptr) {
                sprintf(Message, "*** Fatal - Can't open file %s for writing.", fileName);
                return;
            }
            for (int iSp=0; iSp<MAX_NUM_ECHELLE_APERATURES; iSp++) {
                if (graphType == SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA)
                    sPtr = &spectraData.objectSpectra[iSp];
                else if (graphType == SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA)
                    sPtr = &spectraData.calContSpectra[iSp];
                else
                    sPtr = &spectraData.calBLSpectra[iSp];
                if (sPtr->numPoints <= 0) continue;
                fprintf(fptr, "Sp #, Order #, # of Sp points\n");
                fprintf(fptr, "   %i, %i, %i\n", iSp+1, sPtr->orderNum, sPtr->numPoints);
                fprintf(fptr, "X, Lambda, Y, ySigma\n");
                for (int i=0; i<sPtr->numPoints; i++) {
                    fprintf(fptr, "%.2lf %.2lf %.2lf %.2lf\n", sPtr->points[i].x, sPtr->points[i].lambda, sPtr->points[i].y, sPtr->points[i].ySigma);
                }
            }
            fclose(fptr);
            fptr = nullptr;

            if (graphType == SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA) {
                strncpy(cptr, "_di.dat", 8);
                fptr = fopen(fileName, "w");
                for (int apNum=0; apNum<MAX_NUM_ECHELLE_APERATURES; apNum++) {
                    dPtr = &spectraData.dispersion[apNum];
                    sPtr = &spectraData.calBLSpectra[apNum];
                    if (dPtr->numLines > 0) {
                        fprintf(fptr, "Aperature #, Order #, # of ID Lines\n");
                        fprintf(fptr, "%i, %i, %i\n", apNum+1, sPtr->orderNum, dPtr->numLines);
                        fprintf(fptr, "Line #, Order #, PixelPos, Lambda, fitLamda\n");
                        for (int i=0; i<dPtr->numLines; i++) {
                            fprintf(fptr, "%i %g %g %g\n", i, dPtr->lines[i].pixelPos,
                                    dPtr->lines[i].waveLength, dPtr->lines[i].fitWaveLength);
                        }
                        fprintf(fptr, "Fit order, Fit type, ChiSq\n");
                        fprintf(fptr, "%i %i %g\n", dPtr->fit.fitOrder, dPtr->fit.fitType, dPtr->fit.chiSq);
                        for (int i=0; i<=dPtr->fit.fitOrder; i++) {
                            fprintf(fptr, "%g\n", dPtr->fit.fitParms[i]);
                        }
                    }
                }
                fclose(fptr);
                fptr = nullptr;
            }
            break;

    }
}


void SpectraImageWindow::on_LoadPushButton_clicked() {

    // Ask user for file name of file to load

    QFileDialog dialog(this, "Open File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", DEFAULT_IMAGE_DIRECTORY, "Data (*.dat)");
    QByteArray ba = fileName.toLocal8Bit();
    char *FileName = ba.data();
    FILE *fptr=nullptr;
    char buffer[200], Message[400];
    int iSp, iAp, numPts, nItems, orderNum;
    double x, lambda, y, ySigma;
    SPECTRA *sPtr;
    APERTURE *aPtr;
    DISPERSION *dPtr;
    bool isAperture, isSpectra, isDispersion, isAPPeaks;

    // determine what type of file it is by suffix in name

//    isCalCont = (strstr(FileName, "CalCont") != nullptr);
//    isCalBL = (strstr(FileName, "CalNe") != nullptr);
//    isObject = (strstr(FileName, "Cal") == nullptr);
    isAperture= (strstr(FileName, "_ap") != nullptr);
    isSpectra = (strstr(FileName, "_sp") != nullptr);
    isDispersion = (strstr(FileName, "_di"));
    isAPPeaks = (strstr(FileName, "_pk") != nullptr);

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Fatal - Can't open file %s for reading.", FileName);
        return;
    }
    if (isSpectra) {  // its a spectra file

        do {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {  // Skip header
                PlotCurrentGraph();
                return;
            }
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {  // Assume eof
                PlotCurrentGraph();
                return;
            }
            nItems = sscanf(buffer, "%i, %i, %i", &iSp, &orderNum, &numPts);
            if ((nItems != 3) || (iSp < 1) || (iSp > MAX_NUM_ECHELLE_APERATURES) ||
                (orderNum < -1) || (orderNum > 70) || (numPts < 1) || (numPts > MAX_NUM_AP_POINTS)) {
                sprintf(Message, "*** Fatal - Bad spectra #, order # or # of points from file: %s, %s", FileName, buffer);
                mainWindow->StatusPrint(Message);
                return;
            }
            iSp--;  // Spectra are numbered 1 to N, but need index;

            int graphType = ui->GraphTypeComboBox->currentIndex();
            switch (graphType) {
                case SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA:
                    sPtr = &spectraData.calBLSpectra[iSp];
                    break;
                case SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA:
                    sPtr = &spectraData.calContSpectra[iSp];
                    break;
                case SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA:
                    sPtr = &spectraData.objectSpectra[iSp];
                    break;
                default:
                    return;
                    break;
            }
            sPtr->orderNum = orderNum;

            if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // skip header
                return;
            for (int i=0; i<numPts; i++) {
                if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                    sprintf(Message, "*** Fatal - Bad spectra line from file: %s", FileName);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                nItems = sscanf(buffer, "%lf %lf %lf %lf", &x, &lambda, &y, &ySigma);
                if (nItems != 4) {
                    sprintf(Message, "*** Fatal - Bad spectra line from file: %s, %s", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                sPtr->points[i].x = x;
                sPtr->points[i].y = y;
                sPtr->points[i].ySigma = ySigma;
                sPtr->points[i].lambda = lambda;
            }
            sPtr->numPoints = numPts;
        } while (! feof(fptr));
        SetApertureNum(1);

    } else if (isAperture) {  // its a aperture file

        do {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // Skip header
                return;
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {  // Assume eof
                PlotCurrentGraph();
                return;
            }
            nItems = sscanf(buffer, "%i, %i", &iAp, &numPts);
            if ((nItems != 2) || (iAp < 1) || (iAp > MAX_NUM_ECHELLE_APERATURES) || (numPts < 1) || (numPts > MAX_NUM_AP_POINTS)) {
                sprintf(Message, "*** Fatal - Bad aperture # or # of points from file: %s, %s", FileName, buffer);
                mainWindow->StatusPrint(Message);
                return;
            }
            iAp--;  // Apertures are numbered 1 to N, but need index;

            if (ui->GraphTypeComboBox->currentIndex() == SPECTRAWINDOW_GRAPHTYPE_CALAPS) {
                aPtr = &spectraData.calContAps[iAp];
            } else if (ui->GraphTypeComboBox->currentIndex() == SPECTRAWINDOW_GRAPHTYPE_OBJAPS) {
                aPtr = &spectraData.objectAps[iAp];
            } else
                return;

            // Read in actual aperture data

            if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // skip header
                return;
            for (int i=0; i<numPts; i++) {
                if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                    sprintf(Message, "*** Fatal - Bad aperture line from file: %s", FileName);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                nItems = sscanf(buffer, "%lf %lf %lf", &x, &y, &ySigma);
                if (nItems != 3) {
                    sprintf(Message, "*** Fatal - Bad aperture line from file: %s, %s", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                aPtr->points[i].x = x;
                aPtr->points[i].pixelPos = y;
                aPtr->points[i].sigma = ySigma;
            }

            // Read in fit (smoothed) aperture data

            if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // skip header
                return;
            for (int i=0; i<numPts; i++) {
                if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                    sprintf(Message, "*** Fatal - Bad aperture line from file: %s", FileName);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                nItems = sscanf(buffer, "%lf %lf %lf", &x, &y, &ySigma);
                if (nItems != 3) {
                    sprintf(Message, "*** Fatal - Bad aperture line from file: %s, %s", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                aPtr->fit[i].x = x;
                aPtr->fit[i].pixelPos = y;
                aPtr->fit[i].sigma = ySigma;
            }

            aPtr->numPoints = numPts;
        } while (! feof(fptr));

    } else if (isDispersion) { // Dispersion file: ID lines & fits

        int apNum, numLines;

        // Loop over aperatures

        do {
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) // skip header
                return;
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                return;
            }

            // Get aperature # & # of id lines

            nItems = sscanf(buffer, "%i, %i, %i", &apNum, &orderNum, &numLines);
            if ((nItems != 3) || (apNum < 1) || (apNum > MAX_NUM_ECHELLE_APERATURES) ||
                (orderNum < -1) || (orderNum > 70) || (numLines < 1) || (numLines > MAX_NUM_ID_LINES)) {
                sprintf(Message, "*** Fatal - Bad aperature # or # of points from file: %s, %s", FileName, buffer);
                mainWindow->StatusPrint(Message);
                return;
            }

            // Loop, reading each line's data

            dPtr = &spectraData.dispersion[apNum-1];
            dPtr->numLines = numLines;
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) // skip header
                return;
            for (int i=0; i<numLines; i++) {
                if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                    sprintf(Message, "*** Fatal - Bad ID line in file: %s, %s\n", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                int lineNum;
                double lambda, fitLambda, pixelPos;
                nItems = sscanf(buffer, "%i %lf %lf %lf", &lineNum, &pixelPos, &lambda, &fitLambda);
                if (nItems != 4) {
                    sprintf(Message, "*** Fatal - Bad ID line line from file: %s, %s", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                dPtr->lines[i].pixelPos = pixelPos;
                dPtr->lines[i].waveLength = lambda;
                dPtr->lines[i].fitWaveLength = fitLambda;
            }

            // Loop, reading fit data

            if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // skip header
                return;
            if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                sprintf(Message, "*** Fatal - Can't read fit order, chisq from: %s\n", FileName);
                mainWindow->StatusPrint(Message);
                return;
            }
            int fitOrder, fitType;
            double chiSq;
            nItems = sscanf(buffer, "%i %i %lf", &fitOrder, &fitType, &chiSq);
            if (nItems != 3) {
                sprintf(Message, "*** Fatal - Bad fit order, type or chisq in: %s, %s", FileName, buffer);
                mainWindow->StatusPrint(Message);
                return;
            }
            dPtr->fit.chiSq = chiSq;
            dPtr->fit.fitOrder = fitOrder;
            dPtr->fit.fitType = fitType;
            for (int i=0; i<=fitOrder; i++) {
                if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
                    sprintf(Message, "*** Fatal - Can't read fit parm in: %s", FileName);
                    mainWindow->StatusPrint(Message);
                    return;
                }
                if (sscanf(buffer, "%lf", &dPtr->fit.fitParms[i]) != 1) {
                    sprintf(Message, "*** Fatal - Bad fit parm in %s, %s", FileName, buffer);
                    mainWindow->StatusPrint(Message);
                    return;
                }
            }

        } while (! feof(fptr));
        fclose(fptr);
        fptr = nullptr;
    } else if (isAPPeaks) {
    }
    PlotCurrentGraph();
}


void SpectraImageWindow::on_FitPushButton_clicked() {

    double x[MAX_NUM_ID_LINES], y[MAX_NUM_ID_LINES], sigma[MAX_NUM_ID_LINES];
    double parms[MAX_NUM_DISPERSION_PARMS]={0.0};
    int nLines;
    char Message[200];

    int apNum = GetApertureNum();
    int whichGraph = GetGraphType();
    int fitOrder = GetFitOrder();

    switch (whichGraph) {

        case SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA:

            // Compile list of id'ed lines

            DISPERSION *dPtr = &spectraData.dispersion[apNum-1];
            nLines = 0;
            for (int i=0; i<dPtr->numLines; i++) {
                x[nLines] = dPtr->lines[i].pixelPos;
                y[nLines] = dPtr->lines[i].waveLength;
                sigma[nLines++] = 1.0;
            }

            // For starters, fit to a polynomial

            for (int i=0; i<MAX_NUM_DISPERSION_PARMS; i++) parms[i] = 0.0;
            if (fitOrder+1 > nLines) {
                sprintf(Message, "*** Warning - Fit order: %i, # Lines: %i, not enough lines for fit order.", fitOrder, nLines);
                mainWindow->StatusPrint(Message);
                return;
            }
            dPtr->fit.chiSq = doPolyFit(x, y, sigma, nLines, parms, fitOrder);
            sprintf(Message, "\n*** Info - Fit results for aperture #%i, fit order %i, chisq %lf\n\n",
                    apNum, dPtr->fit.fitOrder, dPtr->fit.chiSq);
            mainWindow->StatusPrint(Message);
            for (int i=0; i<fitOrder+1; i++) {
                sprintf(Message, "*** Info - Dispersion fit parm(%i)= %lf", i, parms[i]);
                mainWindow->StatusPrint(Message);
                dPtr->fit.fitParms[i] = parms[i];
            }
            SetFitChiSq(dPtr->fit.chiSq);
            SetFitParms(parms, 6);

            // Compute order # for this aperture

            SPECTRA *sPtr = &spectraData.calBLSpectra[apNum-1];
            double centerLambda = 0.0;
            double centerX = (sPtr->points[sPtr->numPoints-1].x - sPtr->points[0].x)/2.0 + sPtr->points[0].x;
            for (int i=0; i<=dPtr->fit.fitOrder; i++) {
                centerLambda += dPtr->fit.fitParms[i]*pow(centerX,i);
            }
            double orderNum = 2.0*GRATING_GROOVE_SPACING*sin(GRATING_BLAZE_ANGLE_RAD)/centerLambda;
            sPtr->orderNum = round(orderNum);
            sprintf(Message, "*** Info - Order # for this aperature: %d, center wavelength: %7.2f", sPtr->orderNum, centerLambda);
            mainWindow->StatusPrint(Message);

            // Compute fit wavelengths for all lines & spectra in this aperature

            double fitWavelength;
            for (int i=0; i<dPtr->numLines; i++) {
                fitWavelength = 0.0;
                for (int j=0; j<=fitOrder; j++)
                    fitWavelength += parms[j]*pow(dPtr->lines[i].pixelPos,j);
                sprintf(Message, "*** DEBUG - true,fit: %lf %lf", dPtr->lines[i].waveLength, fitWavelength);
                mainWindow->StatusPrint(Message);
                dPtr->lines[i].fitWaveLength = fitWavelength;
            }

            for (int i=0; i<spectraData.calBLSpectra[apNum-1].numPoints; i++) {
                fitWavelength = 0.0;
                for (int j=0; j<=fitOrder; j++)
                    fitWavelength += parms[j]*pow(spectraData.calBLSpectra[apNum-1].points[i].x,j);
                spectraData.calBLSpectra[apNum-1].points[i].lambda = fitWavelength;
            }

            for (int i=0; i<spectraData.calContSpectra[apNum-1].numPoints; i++) {
                fitWavelength = 0.0;
                for (int j=0; j<=fitOrder; j++)
                    fitWavelength += parms[j]*pow(spectraData.calContSpectra[apNum-1].points[i].x,j);
                spectraData.calContSpectra[apNum-1].points[i].lambda = fitWavelength;
            }

            for (int i=0; i<spectraData.objectSpectra[apNum-1].numPoints; i++) {
                fitWavelength = 0.0;
                for (int j=0; j<=fitOrder; j++)
                    fitWavelength += parms[j]*pow(spectraData.objectSpectra[apNum-1].points[i].x,j);
                spectraData.objectSpectra[apNum-1].points[i].lambda = fitWavelength;
            }
            dPtr->fit.fitOrder = fitOrder;

            // Plot data & results

            InitDispersionGraphs();
            InitDataResidualsGraphs();

            for (int i=0; i<dPtr->numLines; i++) {
                AddGraphPoint2(dPtr->lines[i].pixelPos, dPtr->lines[i].waveLength, 0.0, 0);
                AddGraphPoint3(dPtr->lines[i].pixelPos, dPtr->lines[i].fitWaveLength-dPtr->lines[i].waveLength, 0.0, 0);
            }
            double lambda;
            for (int x=sPtr->points[0].x; x<sPtr->points[sPtr->numPoints-1].x; x++) {
                lambda = 0.0;
                for (int i=0; i<=dPtr->fit.fitOrder; i++)
                    lambda += dPtr->fit.fitParms[i]*pow(x,i);
                AddGraphPoint2(x, lambda, 0.0, 1);
            }
            ui->DataCustomPlot2->rescaleAxes();
            ui->DataCustomPlot2->replot();
            ui->DataCustomPlot3->rescaleAxes();
            ui->DataCustomPlot3->replot();

            break;
    }
}


void SpectraImageWindow::plotSpectra(SPECTRA *sPtr, int apNum) {

    char text[200];

    InitSpectraGraphs();

    SPECTRAPOINT *pPtr;
    for (int x=0; x<sPtr->numPoints; x++) {
        pPtr = &sPtr->points[x];
        if (pPtr->ySigma > 0.0) {
            if (ui->PlotWavelengthRadioButton->isChecked() && (spectraData.dispersion[apNum-1].fit.chiSq >= 0.0))
                AddGraphPoint1(pPtr->lambda, pPtr->y, pPtr->ySigma, 0);
            else
                AddGraphPoint1(pPtr->x, pPtr->y, pPtr->ySigma, 0);
        }
    }

    SetXAxisLabel("Pixel Column #");
    SetYAxisLabel("Flux (ADC)");

    sprintf(text, "Plot of Spectra #%i (Order #%d)", apNum, sPtr->orderNum);
    SetTitle(text);

    if (GetGraphType() == SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA)
        drawIDLineLabels();

    ui->DataCustomPlot1->rescaleAxes();
    ui->DataCustomPlot1->replot();
}


void SpectraImageWindow::plotAPPeaks() {

    FRAME *framePtr = &ccd->Image.light_frame;
    int width = framePtr->w;
    int height = framePtr->h;

    InitFindApGraphs();
    SetGraphType(SPECTRAWINDOW_GRAPHTYPE_APPEAKS);

        // Get pixel values along center row or column

    double pixVal;
    if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {  // Dispersion along rows
        int col = XCenter;
        for (int row=0; row<height; row++) {
            pixVal = double(framePtr->frame[(row)*framePtr->w+col]);
            AddGraphPoint1(double(row), pixVal, -1.0, 0);
            pixVals[row] = pixVal;
        }
        numPixVals = height;
    } else if (spectraSettings.DispAxis == DISPERSION_ALONG_COL) { // Dispersion along cols
        int row = YCenter;
        double pixVal;
        double maxY=-99999.0, minY=99999.0;
        for (int col=0; col<width; col++) {
            pixVal = double(framePtr->frame[(row)*framePtr->w+col]);
            if (pixVal > maxY) maxY = pixVal;
            if (pixVal < minY) minY = pixVal;
            AddGraphPoint1(double(col), pixVal, -1.0, 0);
            pixVals[col] = pixVal;
        }
        numPixVals = width;
    }
    ui->DataCustomPlot1->rescaleAxes();

        // Plot this data

    if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {
        SetXAxisLabel("Pixel Row #");
    } else {
        SetXAxisLabel("Pixel Col #");
    }

    SetYAxisLabel("Pixel value (ADC)");
    char text[160];
    if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {
        sprintf(text, "Plot of col %d", XCenter);
    } else {
        sprintf(text, "Plot of row %d", YCenter);
    }
    SetTitle(text);
    ui->DataCustomPlot1->replot();

    // Mark found aperature peaks on graph

    drawApPeakLabels();

 }


void SpectraImageWindow::plotAPs(APERTURE *aPtr, int apNum) {

    char text[100];

    InitFitApGraphs();
//    if (spectraSettings.isCalContinuousImage)
//        SetGraphType(SPECTRAWINDOW_GRAPHTYPE_CALAPS);
//    else
//        SetGraphType(SPECTRAWINDOW_GRAPHTYPE_OBJAPS);

    APERTUREPOINT *apptr;
    for (int x=0; x<aPtr->numPoints; x++) {
        apptr = &aPtr->points[x];
        AddGraphPoint1(apptr->x, apptr->pixelPos, apptr->sigma, 0);
    }

    if (spectraSettings.DispAxis == DISPERSION_ALONG_ROW) {
        SetXAxisLabel("Pixel Column #");
        SetYAxisLabel("Pixel Row #");
    } else {
        SetXAxisLabel("Pixel Row #");
        SetYAxisLabel("Pixel Col #");
    }

    sprintf(text, "Plot of Aperture #%i", apNum);
    SetTitle(text);

    for (int i=0; i<aPtr->numPoints; i++) {
         AddGraphPoint1(aPtr->fit[i].x, aPtr->fit[i].pixelPos, -1, 1);
    }
    ui->DataCustomPlot1->rescaleAxes();
    ui->DataCustomPlot1->replot();

}


void SpectraImageWindow::PlotCurrentGraph() {

    int graphType = GetGraphType();
    int apNum = GetApertureNum();

    switch(graphType) {

        case SPECTRAWINDOW_GRAPHTYPE_APPEAKS:
            plotAPPeaks();
            break;

        case SPECTRAWINDOW_GRAPHTYPE_CALAPS:
            plotAPs(&spectraData.calContAps[apNum-1], apNum);
            break;

        case SPECTRAWINDOW_GRAPHTYPE_OBJAPS:
            plotAPs(&spectraData.objectAps[apNum-1], apNum);
            break;

        case SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA:
            plotSpectra(&spectraData.calBLSpectra[apNum-1], apNum);
            break;
        case SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA:
            plotSpectra(&spectraData.calContSpectra[apNum-1], apNum);
            break;
        case SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA:
            plotSpectra(&spectraData.objectSpectra[apNum-1], apNum);
            break;
    }
}

void SpectraImageWindow::on_ApertureNumSpinBox_valueChanged(int arg1) {

    if (arg1 > -1) {
        PlotCurrentGraph();
    }
}


void SpectraImageWindow::on_GraphTypeComboBox_currentIndexChanged(int index) {

    if (index > -1) {
        PlotCurrentGraph();
    }
}


void SpectraImageWindow::on_LoadLineListPushButton_clicked() {

    // Ask user for file name of file to load

    QFileDialog dialog(this, "Open File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", DEFAULT_LINE_LIST_DIRECTORY, "Line List (*.csv)");
    QByteArray ba = fileName.toLocal8Bit();
    char *FileName = ba.data();
    FILE *fptr=nullptr;
    char buffer[100], Message[400];

    fptr = fopen(FileName, "r");
    if (fptr == nullptr) {
        sprintf(Message, "*** Warning - Can't open spectral line list file: %s", FileName);
        mainWindow->StatusPrint(Message);
        return;
    }

    if (fgets(buffer, sizeof(buffer), fptr) == nullptr)  // skip header
        return;
    int intensity, nLines;
    double wavelength;
    char element[20];
    nLines = 0;
    IDREFLINE *iPtr;
    do {
        if (fgets(buffer, sizeof(buffer), fptr) == nullptr) {
            fclose(fptr);  // assume at end of file
            break;
        }
        int nItems = sscanf(buffer, "%i %lf %s", &intensity, &wavelength, element);
        if (nItems != 3) {
            sprintf(Message, "*** Warning - Bad format in spectral line list in %s at: %s", FileName, buffer);
            mainWindow->StatusPrint(Message);
        }
//        strncpy(element, &buffer[27], 5);
//        element[5] = 0;
        iPtr = &spectraData.refLineList.lines[nLines];
        strncpy(iPtr->element, element, sizeof(iPtr->element));
        iPtr->intensity = intensity;
        iPtr->wavelength = wavelength;
        nLines++;

    } while ((! feof(fptr)) && (nLines < MAX_NUM_REF_LINES));

    if (nLines >= MAX_NUM_REF_LINES) {
        sprintf(Message, "*** Warning - Truncated spectral line list at %i", MAX_NUM_REF_LINES);
        mainWindow->StatusPrint(Message);
    } else {
        sprintf(Message, "*** Info - Loaded %i spectral reference lines", nLines);
        mainWindow->StatusPrint(Message);
    }
    spectraData.refLineList.numLines = nLines;
}


void SpectraImageWindow::on_PlotPixelRadioButton_clicked(bool checked) {

    if (checked) {

    }
    PlotCurrentGraph();
}


void SpectraImageWindow::on_PlotWavelengthRadioButton_clicked(bool checked) {

    if (checked) {

    }
    PlotCurrentGraph();
}


void SpectraImageWindow::on_ShowApsPushButton_clicked() {


    return;
}

void SpectraImageWindow::DrawApsOnImage() {

    // Trace the apertures onto the spectra image

    APERTURE *aPtr;
    char buffer[50];
    int row, col, pictX, pictY;
    FRAME *light = &ccd->Image.light_frame;

    for (int iAp=0; iAp<MAX_NUM_ECHELLE_APERATURES; iAp++) {
        if (ui->UseCalContApsRadioButton) {
            aPtr = &spectraData.calContAps[iAp];
        } else {
            aPtr = &spectraData.objectAps[iAp];
        }
        col = row = 0;
        for (int i=0; i<aPtr->numPoints; i++) {
            col = aPtr->points[i].x;
            row = aPtr->fit[i].pixelPos;
            ui->ImageImageArea->DrawPixel(col, row, Qt::red);
        }
        sprintf(buffer, "%i", iAp+1);
        spectraImageWindow->FrameToPicture(col+10, row, &pictX, &pictY, light);
        ui->ImageImageArea->DrawText(pictX, pictY, buffer);
    }
}


void SpectraImageWindow::on_ShowApsCheckBox_stateChanged(int arg1) {

    if (arg1) {
    }

    ShowApsOnImage = ui->ShowApsCheckBox->isChecked();
}


bool SpectraImageWindow::isShowAps() {

    return ui->ShowApsCheckBox->isChecked();
}
