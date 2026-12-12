#include "mychartview.h"

#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

//ImageArea::ImageArea(QWidget *parent)
//    : QWidget(parent)

MyChartView::MyChartView(QWidget *parent) : QChartView(parent)
{

    setAttribute(Qt::WA_StaticContents);
    modified = false;
    myPenWidth = 1;
    myPenColor = Qt::blue;
    setMouseTracking(true);
    whichWindow = SPECTRAIMAGEWINDOW;
    zoomXMin = zoomXMax = zoomYMin = zoomYMax = -999;
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    xMinG = xMaxG = -999;
}


void MyChartView::mousePressEvent(QMouseEvent *event) {

    if (event != nullptr) {

    }
//    if (event->button() == Qt::LeftButton) {
//        firstPointLeftButton = event->pos();
//    } else if (event->button() == Qt::RightButton) {
//        firstPointRightButton = event->pos();
//    }
}


void MyChartView::mouseReleaseEvent(QMouseEvent *event) {

    if (event != nullptr) {

    }
//    int mouseX = event->x();
//    int mouseY = event->y();

//    switch(whichWindow) {
//        case SPECTRAIMAGEWINDOW:
//            if (event->button() == Qt::LeftButton) {
//                lastPointLeftButton = event->pos();
//                if (abs(firstPointLeftButton.x()-lastPointLeftButton.x()) > 3) {
//                    auto const scenePoint1 = this->mapToScene(firstPointLeftButton);
//                    auto const charItemPos1 =  this->chart()->mapFromScene(scenePoint1);
//                    auto const value1 = this->chart()->mapToValue(charItemPos1);
//                    auto const scenePoint2 = this->mapToScene(lastPointLeftButton);
//                    auto const charItemPos2 =  this->chart()->mapFromScene(scenePoint2);
//                    auto const value2 = this->chart()->mapToValue(charItemPos2);
//                    zoomArea  = QRectF(value1, value2);
//                    spectraImageWindow->SetXAxisRange(value1.x(), value2.x());
//                    spectraImageWindow->SetYAxisRange(value1.y(), value2.y());
//                } else {
//                    return;
//                }
//            } else if (event->button() == Qt::RightButton) {
//                lastPointRightButton = event->pos();
//            }
//            break;
//    }
}


void MyChartView::mouseMoveEvent(QMouseEvent *event) {

    if (event != nullptr) {

    }
}


void MyChartView::mouseDoubleClickEvent(QMouseEvent *event) {

    if (event != nullptr) {

    }
//    int mouseX = event->position().x();
//    int mouseY = event->position().y();
////    int mouseX = event->x();
////    int mouseY = event->y();
//    int frameX, frameY;
//    FRAME *light;

//    switch (whichWindow) {
//        case SPECTRAIMAGEWINDOW:
//            light = &ccd->Image.light_frame;
//            spectraImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
//            if (event->button() == Qt::LeftButton) {
//            } else if (event->button() == Qt::RightButton) {
//            }
//            break;
//    }
}


void MyChartView::keyPressEvent(QKeyEvent *event) {

    if (event != nullptr) {

    }
//    char buffer[80];
//    double x[MAX_NUM_SPECTRA_FIT_POINTS];
//    double y[MAX_NUM_SPECTRA_FIT_POINTS];
//    double z[MAX_NUM_SPECTRA_FIT_POINTS];
//    double sig[MAX_NUM_SPECTRA_FIT_POINTS];
//    double parms[4];
//    int numPoints = 0;
//    double zMax = -999.0;
//    int iMax = 0;
//    double lambda = -1.0;
//    double covar[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], alpha[MAX_NUM_FIT_PARMS][MAX_NUM_FIT_PARMS], chisq, ochisq;
//    int Success;

//    switch (event->key()) {
//        case Qt::Key_G:
//            if (xMinG < 0) {
//                spectraImageWindow->GetGraphX(buffer, sizeof(buffer));
//                sscanf(buffer, "%d", &xMinG);
//            } else {
//                spectraImageWindow->GetGraphX(buffer, sizeof(buffer));
//                sscanf(buffer, "%d", &xMaxG);
//                numPoints = 0;
//                for (int i=xMinG; i<xMaxG; i++) {
//                    x[numPoints] = spectraSettings.spectra[0].points[i].x;
//                    y[numPoints] = 0.0;
//                    z[numPoints] = spectraSettings.spectra[0].points[i].y;
//                    if (z[numPoints] > 1.0) {
//                        sig[numPoints] = sqrt(z[numPoints]);
//                    } else {
//                        sig[numPoints] = 1.0;
//                    }
//                    if (z[numPoints] > zMax) {
//                        zMax = z[numPoints];
//                        iMax = i;
//                    }
//                    if (++numPoints >= MAX_NUM_SPECTRA_FIT_POINTS) break;
//                }
//                parms[0] = double(iMax);
//                parms[1] = 15.0;
//                parms[2] = zMax- z[0];
//                parms[3] = z[0];
//                fitFunctionType = FIT_FUNCTION_GAUSSIAN1D;
//                Success = mrqmin(x, y, z, sig, numPoints, parms, covar, alpha, &chisq, &lambda, 4);
//                if (! Success) {
//                    mainWindow->StatusPrint("*** Warning - Gaussian spectra Fit failed...\n");
//                    xMinG = -999;
//                    return;
//                }

//                do {
//                    ochisq = chisq;
//                    Success = mrqmin(x,y,z,sig,numPoints,parms,covar,alpha,&chisq,&lambda, 4);
//                    if (! Success) {
//                        mainWindow->StatusPrint("*** Warning - Gaussian spectra Fit failed...\n");
//                        xMinG = -999;
//                        return;
//                    }
//                } while (((chisq>=ochisq) || (fabs(ochisq-chisq)>1.0)) &&
//                         (fabs(log10(lambda)) < 30.0));

//                lambda = 0.0;
//                Success = mrqmin(x,y,z,sig,numPoints,parms,covar,alpha,&chisq,&lambda, 4);
//                if (! Success) {
//                    mainWindow->StatusPrint("*** Warning - Gaussian spectra Fit failed...\n");
//                    xMinG = -999;
//                    return;
//                }
//                parms[1] = fabs(parms[1]);
//                spectraImageWindow->ClearFitSeries();
//                for (int i=0; i<numPoints; i++) {
//                   spectraImageWindow->AddDataPointFit(x[i], gaussian1D(parms[2], parms[1], parms[0], x[i])+parms[3]);
//                }
//                spectraImageWindow->UpdateChart();
//                sprintf(buffer, "%0.1f", parms[0]);
//                spectraImageWindow->SetFitCenter(buffer);
//                sprintf(buffer, "%0.1f", parms[1]*2.34);
//                spectraImageWindow->SetFitFWHM(buffer);
//                sprintf(buffer, "%0.1f", parms[2]);
//                spectraImageWindow->SetFitMax(buffer);
//                sprintf(buffer, "%0.1f", chisq);
//                spectraImageWindow->SetChiSq(buffer);
//                sprintf(buffer, "%0.1f", parms[3]);
//                spectraImageWindow->SetBgnd(buffer);
//                xMinG = -999;
//            }
//            break;
//        case Qt::Key_Space:
//            spectraImageWindow->ResetRanges();
//            break;
//    }
}


//void MyChartView::clearImage() {

//    return;
//}


//void MyChartView::paintEvent(QPaintEvent *event) {

//    QPainter painter(this);
//    QRect dirtyRect = event->rect();
//    QChartView::repaint(dirtyRect);
//    painter.drawImage(dirtyRect, image, dirtyRect);
//    return;
//}


//void MyChartView::resizeEvent(QResizeEvent *event) {

//    return;
//}


//void MyChartView::print() {

//    return;
//}
