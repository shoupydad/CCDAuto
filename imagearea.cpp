#include "imagearea.h"
#include "mainwindow.h"
//#include <QtWidgets>
#include <QTransform>

#include "doroutines.h"
#include "spectraimagewindow.h"

#if defined(QT_PRINTSUPPORT_LIB)
#include <QtPrintSupport/qtprintsupportglobal.h>
#if QT_CONFIG(printdialog)
#include <QPrinter>
#include <QPrintDialog>
#endif
#endif

#include "externs.h"

extern MainWindow *mainWindow;

ImageArea::ImageArea(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StaticContents);
    modified = false;
    myPenWidth = 1;
    myPenColor = Qt::blue;
    setMouseTracking(true);
    whichWindow = -1;
    curZoom = 1.0;
    leftButtonDown = false;
    rightButtonDown = false;
    drawROIBoxes = false;
    ROIBox.setWidth(0);
}


void ImageArea::SetWhichWindow(int whichWindow) {

    this->whichWindow = whichWindow;
}


void ImageArea::setImage(QImage *newImage) {

    this->image = *newImage;

    drawROIBoxes = leftButtonDown = rightButtonDown = false;
    ClearROIBox();
    curZoom = 1.0;
    DisplayedImage = image.scaled(image.width()*curZoom, image.height()*curZoom, Qt::KeepAspectRatio, Qt::FastTransformation);

    QSize imageSize = DisplayedImage.size();
    resize(imageSize);
    update();
}


void ImageArea::zoomImage(double zoom, int x, int y) {

    int newImageWidth, newImageHeight;
    QSize imageSize = DisplayedImage.size();

    // If neg. zoom, keep zoom as is

    if (zoom > 0.0) {
        curZoom = qMin(zoom, 10.0);
        curZoom = qMax(zoom, 0.1);
    }

    switch(whichWindow) {
        case CURRENTIMAGEWINDOW:
            if (currentImageWindow->isROIOn() && ROIBox.isValid()) {
                newImageWidth = ROIBox.width()*curZoom;
                newImageHeight = ROIBox.height()*curZoom;
                DisplayedImage = image.copy(ROIBox);
                DisplayedImage = DisplayedImage.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            } else {
                newImageWidth = image.width()*curZoom;
                newImageHeight = image.height()*curZoom;
                DisplayedImage = image.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            }
            resize(imageSize);
            SetImageScrollAreaSize(whichWindow, newImageWidth, newImageHeight);
            currentImageWindow->SetScrollAreaCenterPoint(x, y, DisplayedImage.width(), DisplayedImage.height(), curZoom);
            break;
        case ASTROMETRYWINDOWIMAGE:
            newImageWidth = image.width()*curZoom;
            newImageHeight = image.height()*curZoom;
            DisplayedImage = image.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            resize(imageSize);
            SetImageScrollAreaSize(whichWindow, newImageWidth, newImageHeight);
            astrometryWindow->SetScrollAreaCenterPoint(whichWindow, x, y, DisplayedImage.width(), DisplayedImage.height(), curZoom);
            break;
        case ASTROMETRYWINDOWCHART:
            newImageWidth = image.width()*curZoom;
            newImageHeight = image.height()*curZoom;
            DisplayedImage = image.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            resize(DisplayedImage.size());
            SetImageScrollAreaSize(whichWindow, newImageWidth, newImageHeight);
            astrometryWindow->SetScrollAreaCenterPoint(whichWindow, x, y, DisplayedImage.width(), DisplayedImage.height(), curZoom);
            break;
        case SPECTRAIMAGEWINDOW:
            if (spectraImageWindow->isROIOn() && ROIBox.isValid()) {
                newImageWidth = ROIBox.width()*curZoom;
                newImageHeight = ROIBox.height()*curZoom;
                DisplayedImage = image.copy(ROIBox);
                DisplayedImage = DisplayedImage.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            } else {
                newImageWidth = image.width()*curZoom;
                newImageHeight = image.height()*curZoom;
                DisplayedImage = image.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            }
            resize(imageSize);
            SetImageScrollAreaSize(whichWindow, newImageWidth, newImageHeight);
            spectraImageWindow->SetScrollAreaCenterPoint(x, y, DisplayedImage.width(), DisplayedImage.height(), curZoom);
            break;
        case CURRENTFOCUSIMAGEWINDOW:
            if (autoFocusCalDialog->isROIOn() && ROIBox.isValid()) {
                newImageWidth = ROIBox.width()*curZoom;
                newImageHeight = ROIBox.height()*curZoom;
                DisplayedImage = image.copy(ROIBox);
                DisplayedImage = DisplayedImage.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            } else {
                newImageWidth = image.width()*curZoom;
                newImageHeight = image.height()*curZoom;
                DisplayedImage = image.scaled(newImageWidth, newImageHeight, Qt::KeepAspectRatio, Qt::FastTransformation);
            }
            resize(imageSize);
            SetImageScrollAreaSize(whichWindow, newImageWidth, newImageHeight);
            autoFocusCalDialog->SetScrollAreaCenterPoint(x, y, DisplayedImage.width(), DisplayedImage.height(), curZoom);
            break;
    }

    update();
}




void ImageArea::clearImage() {

    image.fill(qRgb(255, 255, 255));
    modified = true;
    update();
}


void ImageArea::mousePressEvent(QMouseEvent *event) {

    if (event->button() == Qt::LeftButton) {
        firstPointLeftButton.setX(event->pos().x()/curZoom);
        firstPointLeftButton.setY(event->pos().y()/curZoom);
        leftButtonDown = true;
        drawROIBoxes = false;
    } else if (event->button() == Qt::RightButton) {
        firstPointRightButton.setX(event->pos().x()/curZoom);
        firstPointRightButton.setY(event->pos().y()/curZoom);
        rightButtonDown = true;
    }
}


void ImageArea::mouseReleaseEvent(QMouseEvent *event) {

    int mouseX = event->position().x()/curZoom;
//    int mouseX = event->x()/curZoom;
    int mouseY = event->position().y()/curZoom;
//    int mouseY = event->y()/curZoom;
    int xmin, ymin, xmax, ymax;
    double FWHM;
    int Found, frameX, frameY;
    char buffer[80];
    FRAME *light;
    double delx, dely, dist;
    int i, hours, degs, mins;
    double secs;

    light = &ccd->Image.light_frame;
    switch(whichWindow) {
        case CURRENTIMAGEWINDOW:
            currentImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);

            if (event->button() == Qt::LeftButton) {  // Left mouse button for "Region of Interest" (ROI)
                lastPointLeftButton.setX(mouseX);
                lastPointLeftButton.setY(mouseY);
                leftButtonDown = false;
                if (currentImageWindow->isROIOn()) {
                    ZoomToROI(&ROIBox);
                }
                if (abs(firstPointLeftButton.x()-lastPointLeftButton.x()) < 3) {
                    if (pickAlignStarDialog != nullptr) {
                        sprintf(buffer, "%d", frameX);
                        pickAlignStarDialog->SetStarXText(buffer);
                        sprintf(buffer, "%d", frameY);
                        pickAlignStarDialog->SetStarYText(buffer);
                    } else {
                        return;
                    }

                }
            } else if (event->button() == Qt::RightButton) {  // Right mouse button for selecting/measuring star
                lastPointRightButton.setX(mouseX);
                lastPointRightButton.setY(mouseY);
                xmin = int(frameX - photometrySettings.findRadius);
                if (xmin < 0)
                    xmin = 0;
                ymin = int(frameY - photometrySettings.findRadius);
                if (ymin < 0)
                    ymin = 0;
                xmax = int(frameX + photometrySettings.findRadius);
                if (xmax > light->w)
                    xmax = light->w;
                ymax = int(frameY + photometrySettings.findRadius);
                if (ymax > light->h)
                    ymax = light->h;
                STAR star;
                Found = FindStar(light, xmin, ymin, xmax, ymax, &star);
                if (Found) {
                    star.standardStar = nullptr;
                    sprintf(buffer, "%f", star.x);
                    currentImageWindow->SetStellarPSFX(buffer);
                    sprintf(buffer, "%f", star.y);
                    currentImageWindow->SetStellarPSFY(buffer);
                    sprintf(buffer, "%d", star.max);
                    currentImageWindow->SetStellarPSFMax(buffer);
                    doHalfFluxDiameter(&ccd->Image, &star);
                    FWHM = star.hfd;  // initial estimate for FWHM is half flux diameter
                    doPhotometry(&ccd->Image, CURRENTIMAGEWINDOW, false, &star);
                    if (defineListDialog == nullptr)
                        defineListDialog = new DefineListDialog();
                    if (strlen(ccd->Image.ObjectName) > 0) {
                        sprintf(star.starID, "%s-%03i", ccd->Image.ObjectName, defineListDialog->currentStarNum);
                    } else {
                        sprintf(star.starID, "unknown-%03i", defineListDialog->currentStarNum);
                    }
                    defineListDialog->currentStarNum++;

                    currentImageWindow->MarkStar(&star);
                    sprintf(buffer, "%6.2f", FWHM);
                    currentImageWindow->SetStellarPSFFWHM(buffer);
                    sprintf(buffer, "%6.3f+/-%5.3f", star.mag, star.magErr);
                    currentImageWindow->SetPhotometryMag(buffer);
                    sprintf(buffer, "%8.0f", star.skyFlux);
                    currentImageWindow->SetSkyFlux(buffer);
                    sprintf(buffer, "%8.0f", star.flux);
                    currentImageWindow->SetStarFlux(buffer);
                }
            }
            break;
        case ASTROMETRYWINDOWIMAGE:
            astrometryWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);

            if (event->button() == Qt::LeftButton) {
                lastPointLeftButton.setX(mouseX);
                lastPointLeftButton.setY(mouseY);
                if (abs(firstPointLeftButton.x()-lastPointLeftButton.x()) < 3) {
                    if (pickAlignStarDialog != nullptr) {
                        sprintf(buffer, "%d", frameX);
                        pickAlignStarDialog->SetStarXText(buffer);
                        sprintf(buffer, "%d", frameY);
                        pickAlignStarDialog->SetStarYText(buffer);
                    } else {
                        return;
                    }

                }
            } else if (event->button() == Qt::RightButton) {
                lastPointRightButton.setX(mouseX);
                lastPointRightButton.setY(mouseY);
                xmin = int(frameX - photometrySettings.findRadius);
                if (xmin < 0)
                    xmin = 0;
                ymin = int(frameY - photometrySettings.findRadius);
                if (ymin < 0)
                    ymin = 0;
                xmax = int(frameX + photometrySettings.findRadius);
                if (xmax > light->w)
                    xmax = light->w;
                ymax = int(frameY + photometrySettings.findRadius);
                if (ymax > light->h)
                    ymax = light->h;
                STAR star;
                Found = FindStar(light, xmin, ymin, xmax, ymax, &star);
                if (Found) {
                    sprintf(buffer, "%f", star.x);
                    astrometryWindow->SetObjectXLabel(buffer);
                    sprintf(buffer, "%f", star.y);
                    astrometryWindow->SetObjectYLabel(buffer);
                    sprintf(buffer, "%d", star.max);
                    astrometryWindow->SetObjectMaxLabel(buffer);
                    doHalfFluxDiameter(&ccd->Image, &star);
                    FWHM = star.hfd;  // initial estimate for FWHM is half flux diameter
                    doPhotometry(&ccd->Image, ASTROMETRYWINDOWIMAGE, false, &star);
                    astrometryWindow->MarkStar(&star);
                    sprintf(buffer, "%6.2f", FWHM);
                    astrometryWindow->SetObjectFWHMLabel(buffer);
                    sprintf(buffer, "%6.3f+/-%5.3f", star.mag, star.magErr);
                    astrometryWindow->SetObjectMagLabel(buffer);
                }
            }
            break;
        case ASTROMETRYWINDOWCHART:

            mouseX *= curZoom;  // Take out zoom factor for chart.
            mouseY *= curZoom;

            // If left button clicked, do nothing

            if (event->button() == Qt::LeftButton) {

            } else if (event->button() == Qt::RightButton) {  // If right button clicked, mark reference star
                dist = 999.0;
                for (i=0; i<refStars.numStars; i++) {
                    delx = mouseX - refStars.x[i];
                    dely = mouseY - refStars.y[i];
                    dist = delx*delx + dely*dely;
                    if (dist > 0.0) dist = sqrt(dist);
                    if (dist < 5.0)
                        break;
                }
                if (dist < 5.0) {
                    ConvertRAtoHMS(refStars.RA[i], &hours, &mins, &secs);
                    sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
                    astrometryWindow->SetStarRALabel(buffer);
                    ConvertDECtoDMS(refStars.DEC[i], &degs, &mins, &secs);
                    sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
                    astrometryWindow->SetStarDECLabel(buffer);
                    sprintf(buffer, "%f", refStars.Mag[i]);
                    astrometryWindow->SetStarMagLabel(buffer);
                    refStars.Marked[i] = true;
                }
            }
            update();
            break;
        case SPECTRAIMAGEWINDOW:
            spectraImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);

            if (event->button() == Qt::LeftButton) {
                lastPointLeftButton.setX(mouseX);
                lastPointLeftButton.setY(mouseY);

//                if (abs(firstPointLeftButton.x()-lastPointLeftButton.x()) < 3) {
//                } else {
//                    return;
//                }
            } else if (event->button() == Qt::RightButton) {
                lastPointRightButton.setX(mouseX);
                lastPointRightButton.setY(mouseY);
            }
            break;
    case CURRENTFOCUSIMAGEWINDOW:
        autoFocusCalDialog->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);

        if (event->button() == Qt::LeftButton) {
            lastPointLeftButton.setX(mouseX);
            lastPointLeftButton.setY(mouseY);
            if (abs(firstPointLeftButton.x()-lastPointLeftButton.x()) < 3) {
                if (pickAlignStarDialog != nullptr) {
                    sprintf(buffer, "%d", frameX);
                    pickAlignStarDialog->SetStarXText(buffer);
                    sprintf(buffer, "%d", frameY);
                    pickAlignStarDialog->SetStarYText(buffer);
                } else {
                    return;
                }

            }
        } else if (event->button() == Qt::RightButton) {
            lastPointRightButton.setX(mouseX);
            lastPointRightButton.setY(mouseY);
            xmin = int(frameX - photometrySettings.findRadius);
            if (xmin < 0)
                xmin = 0;
            ymin = int(frameY - photometrySettings.findRadius);
            if (ymin < 0)
                ymin = 0;
            xmax = int(frameX + photometrySettings.findRadius);
            if (xmax > light->w)
                xmax = light->w;
            ymax = int(frameY + photometrySettings.findRadius);
            if (ymax > light->h)
                ymax = light->h;
            STAR star;
            Found = FindStar(light, xmin, ymin, xmax, ymax, &star);
            if (Found) {
                sprintf(buffer, "%f", star.x);
                autoFocusCalDialog->SetStellarPSFX(buffer);
                sprintf(buffer, "%f", star.y);
                autoFocusCalDialog->SetStellarPSFY(buffer);
                sprintf(buffer, "%d", star.max);
                autoFocusCalDialog->SetStellarPSFMax(buffer);
                doHalfFluxDiameter(&ccd->Image, &star);
                autoFocusCalDialog->MarkStar(star.x, star.y);
                FWHM = star.hfd;  // initial estimate for FWHM is half flux diameter
                doPhotometry(&ccd->Image, CURRENTFOCUSIMAGEWINDOW, false, &star);
                sprintf(buffer, "%6.2f", FWHM);
                autoFocusCalDialog->SetStellarPSFFWHM(buffer);
                sprintf(buffer, "%6.3f+/-%5.3f", star.mag, star.magErr);
                autoFocusCalDialog->SetPhotometryMag(buffer);
                sprintf(buffer, "%8.0f", star.skyFlux);
                autoFocusCalDialog->SetSkyFlux(buffer);
                sprintf(buffer, "%8.0f", star.flux);
                autoFocusCalDialog->SetStarFlux(buffer);
            }
        }
        break;
    }
}


void ImageArea::mouseMoveEvent(QMouseEvent *event) {

    int mouseX = event->position().x()/curZoom;
    int mouseY = event->position().y()/curZoom;
//    int mouseX = event->x()/curZoom;
//    int mouseY = event->y()/curZoom;
    int x, y;
    char buffer[160];
    int hours, degs, mins, frameX, frameY;
    double ra, dec;
    double secs;
    FRAME *light;
    int ipix, pictboxfullw, pictboxfullh;

    light = &ccd->Image.light_frame;
    x = light->x;
    y = light->y;

    switch (whichWindow) {

        case CURRENTIMAGEWINDOW:
            if (event->buttons() == Qt::LeftButton) {
                currentImageWindow->LastMouseDownX = mouseX;
                currentImageWindow->LastMouseDownY = mouseY;
                lastPointLeftButton.setX(mouseX);
                lastPointLeftButton.setY(mouseY);
            }
            if (currentImageWindow->isROIOn() && leftButtonDown) {
//                currentImageWindow->FrameToPicture(mouseX, mouseY, &x1, &y1, light);
                if ((firstPointLeftButton.x() < lastPointLeftButton.x()) &&
                    (firstPointLeftButton.y() < lastPointLeftButton.y())) {
                    ROIBox.setTopLeft(firstPointLeftButton);
                    ROIBox.setBottomRight(lastPointLeftButton);
                    drawROIBoxes = true;
                    update();
                }
            }
            currentImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            sprintf(buffer, "%d", frameX);
            currentImageWindow->SetCurrentPixelX(buffer);
            sprintf(buffer, "%d", frameY);
            currentImageWindow->SetCurrentPixelY(buffer);
            if (light->frame == nullptr)
                return;
            if ((frameX >= light->w+x) || (frameX < x) || (frameY >= light->h+y) || (frameY < y))
                return;
            ipix = XYtoPixel(light,frameX,frameY); // Changed to macro (doRoutines.h) ALS - 04-03-09
            sprintf(buffer, "%d", light->frame[ipix]);
            currentImageWindow->SetCurrentPixelValue(buffer);
            if ((plateSolution.status == 0) || (ccd->Image.wcsValid)) {
                Pixel2Equatorial(double(frameX), double(frameY), &ra, &dec);
                ConvertRAtoHMS(ra, &hours, &mins, &secs);
                sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
                currentImageWindow->SetImageCurrentPositionRALabel(buffer);
                ConvertDECtoDMS(dec, &degs, &mins, &secs);
                sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
                currentImageWindow->SetImageCurrentPositionDECLabel(buffer);
            }
            break;

        case ASTROMETRYWINDOWIMAGE:
            light = &ccd->Image.light_frame;
            astrometryWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            if ((plateSolution.status == 0) || (ccd->Image.wcsValid)) {
                Pixel2Equatorial(double(frameX), double(frameY), &ra, &dec);
                ConvertRAtoHMS(ra, &hours, &mins, &secs);
                sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
                astrometryWindow->SetImageCurrentPositionRALabel(buffer);
                ConvertDECtoDMS(dec, &degs, &mins, &secs);
                sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
                astrometryWindow->SetImageCurrentPositionDECLabel(buffer);
            }
            sprintf(buffer, "%i", frameX);
            astrometryWindow->SetImageCurrentPositionXLabel(buffer);
            sprintf(buffer, "%i", frameY);
            astrometryWindow->SetImageCurrentPositionYLabel(buffer);

            break;

        case ASTROMETRYWINDOWCHART:
            pictboxfullw = width();
            pictboxfullh = height();
            ra = (pictboxfullw - mouseX)*refStars.ChartXScale +refStars.ChartMinRA;
            if (ra >= 24.0) ra -= 24.0;
            if (ra < 0.0) ra += 24.0;
            ConvertRAtoHMS(ra, &hours, &mins, &secs);
            sprintf(buffer, "%02d:%02d:%04.2f", hours, mins, secs);
            astrometryWindow->SetChartCurrentPositionRALabel(buffer);
            dec = (pictboxfullh-mouseY)*refStars.ChartYScale + refStars.ChartMinDEC;
            ConvertDECtoDMS(dec, &degs, &mins, &secs);
            sprintf(buffer, "%03d:%02d:%04.2f", degs, mins, secs);
            astrometryWindow->SetChartCurrentPositionDECLabel(buffer);
            break;

        case SPECTRAIMAGEWINDOW:
            if (event->buttons() == Qt::LeftButton) {
                spectraImageWindow->LastMouseDownX = mouseX;
                spectraImageWindow->LastMouseDownY = mouseY;
            }
            light = &ccd->Image.light_frame;
            spectraImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            sprintf(buffer, "%d", frameX);
            spectraImageWindow->SetPixelX(buffer);
            sprintf(buffer, "%d", frameY);
            spectraImageWindow->SetPixelY(buffer);
            if (light->frame == nullptr)
                return;
            if ((frameX >= light->w+x) || (frameX < x) || (frameY >= light->h+y) || (frameY < y))
                return;
            ipix = XYtoPixel(light,frameX,frameY); // Changed to macro (doRoutines.h) ALS - 04-03-09
            sprintf(buffer, "%d", light->frame[ipix]);
            spectraImageWindow->SetPixelValue(buffer);
            break;

        case CURRENTFOCUSIMAGEWINDOW:
            if (event->buttons() == Qt::LeftButton) {
                autoFocusCalDialog->LastMouseDownX = mouseX;
                autoFocusCalDialog->LastMouseDownY = mouseY;
            }
            autoFocusCalDialog->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            sprintf(buffer, "%d", frameX);
            autoFocusCalDialog->SetCurrentPixelX(buffer);
            sprintf(buffer, "%d", frameY);
            autoFocusCalDialog->SetCurrentPixelY(buffer);
            if (light->frame == nullptr)
                return;
            if ((frameX >= light->w+x) || (frameX < x) || (frameY >= light->h+y) || (frameY < y))
                return;
            ipix = XYtoPixel(light,frameX,frameY); // Changed to macro (doRoutines.h) ALS - 04-03-09
            sprintf(buffer, "%d", light->frame[ipix]);
            autoFocusCalDialog->SetCurrentPixelValue(buffer);
            break;
    }
}


void ImageArea::mouseDoubleClickEvent(QMouseEvent *event) {

    int mouseX = event->position().x()/curZoom;
    int mouseY = event->position().y()/curZoom;
//    int mouseX = event->x()/curZoom;
//    int mouseY = event->y()/curZoom;
    int xmin, ymin, xmax, ymax;
    int frameX, frameY;
    bool Found;
    FRAME *light;

    switch (whichWindow) {
        case CURRENTIMAGEWINDOW:
            light = &ccd->Image.light_frame;
            currentImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            if (event->button() == Qt::LeftButton) {
            } else if (event->button() == Qt::RightButton) {
                xmin = int(frameX - photometrySettings.findRadius);
                if (xmin < 0)
                    xmin = 0;
                ymin = int(frameY - photometrySettings.findRadius);
                if (ymin < 0)
                    ymin = 0;
                xmax = int(frameX + photometrySettings.findRadius);
                if (xmax > ccd->Image.light_frame.w)
                    xmax = ccd->Image.light_frame.w;
                ymax = int(frameY + photometrySettings.findRadius);
                if (ymax > ccd->Image.light_frame.h)
                    ymax = ccd->Image.light_frame.h;
                STAR star;
                Found = FindStar(&ccd->Image.light_frame, xmin, ymin, xmax, ymax, &star);
                if (Found) {
                    currentImageWindow->UnmarkStar(star.x, star.y);
                }
            }
            break;
        case ASTROMETRYWINDOWIMAGE:
            light = &ccd->Image.light_frame;
            astrometryWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            if (event->button() == Qt::LeftButton) {
            } else if (event->button() == Qt::RightButton) {
                xmin = int(frameX - photometrySettings.findRadius);
                if (xmin < 0)
                    xmin = 0;
                ymin = int(frameY - photometrySettings.findRadius);
                if (ymin < 0)
                    ymin = 0;
                xmax = int(frameX + photometrySettings.findRadius);
                if (xmax > light->w)
                    xmax = light->w;
                ymax = int(frameY + photometrySettings.findRadius);
                if (ymax > light->h)
                    ymax = light->h;
                STAR star;
                Found = FindStar(light, xmin, ymin, xmax, ymax, &star);
                if (Found) {
                    astrometryWindow->UnmarkStar(star.x, star.y);
                }
            }
            break;
        case SPECTRAIMAGEWINDOW:
            light = &ccd->Image.light_frame;
            spectraImageWindow->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            if (event->button() == Qt::LeftButton) {
            } else if (event->button() == Qt::RightButton) {
            }
            break;
        case CURRENTFOCUSIMAGEWINDOW:
            light = &ccd->Image.light_frame;
            autoFocusCalDialog->PictureToFrame(mouseX, mouseY, &frameX, &frameY, light);
            if (event->button() == Qt::LeftButton) {
            } else if (event->button() == Qt::RightButton) {
                xmin = int(frameX - photometrySettings.findRadius);
                if (xmin < 0)
                    xmin = 0;
                ymin = int(frameY - photometrySettings.findRadius);
                if (ymin < 0)
                    ymin = 0;
                xmax = int(frameX + photometrySettings.findRadius);
                if (xmax > ccd->Image.light_frame.w)
                    xmax = ccd->Image.light_frame.w;
                ymax = int(frameY + photometrySettings.findRadius);
                if (ymax > ccd->Image.light_frame.h)
                    ymax = ccd->Image.light_frame.h;
                STAR star;
                Found = FindStar(&ccd->Image.light_frame, xmin, ymin, xmax, ymax, &star);
                if (Found) {
                    autoFocusCalDialog->UnmarkStar(star.x, star.y);
                }
            }
            break;
    }
}


void ImageArea::DrawPixel(int x, int y, QColor color) {

    int pictX, pictY;
    QPainter painter(this);
    FRAME *light = &ccd->Image.light_frame;

    spectraImageWindow->FrameToPicture(x, y, &pictX, &pictY, light);
    painter.setPen(color);
    painter.drawPoint(pictX*curZoom, pictY*curZoom);
}


void ImageArea::drawMarkedStars() {

    STAR *sptr;
    int x1, y1, x2, y2, starX, starY, h, w, starNum;
    double AperRad, SkyInnerRad, SkyOuterRad;
    char text[20];
    FRAME *light;
    QPainter painter(this);

    light = &ccd->Image.light_frame;
    AperRad = photometrySettings.aperatureRadius;
    SkyInnerRad = photometrySettings.skyInnerRadius;
    SkyOuterRad = photometrySettings.skyOuterRadius;
    starNum = 0;

    switch (whichWindow) {
        case CURRENTIMAGEWINDOW:

            sptr = currentImageWindow->MarkedStarList;
            while (sptr != nullptr) {

                if (! sptr->measured) {
                    painter.setPen(Qt::GlobalColor::yellow);
                } else if (starNum == 0) {
                    painter.setPen(Qt::GlobalColor::green);
                } else {
                    painter.setPen(Qt::GlobalColor::red);
                }

                // Draw "+" at star

                currentImageWindow->FrameToPicture(int(round(sptr->x)), int(round(sptr->y)), &starX, &starY, light);
                currentImageWindow->FrameToPicture(int(round(sptr->x-5.0)), int(round(sptr->y-5.0)), &x1, &y1, light);
                currentImageWindow->FrameToPicture(int(round(sptr->x+5.0)), int(round(sptr->y+5.0)), &x2, &y2, light);
                painter.drawLine(starX*curZoom, y1*curZoom, starX*curZoom, y2*curZoom);
                painter.drawLine(x1*curZoom,starY*curZoom, x2*curZoom, starY*curZoom);

                // Draw circle for star aperature

                currentImageWindow->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
                x1 = int(round(x1 - AperRad));
                y1 = int(round(y1 - AperRad));
                h = w = int(2.0*AperRad);
                painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

                // Draw circles for Sky inner & outer rings

                currentImageWindow->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
                x1 = int(round(x1 - SkyInnerRad));
                y1 = int(round(y1 - SkyInnerRad));
                h = w = int(2.0*SkyInnerRad);
                painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

                currentImageWindow->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
                x1 = int(round(x1 - SkyOuterRad));
                y1 = int(round(y1 - SkyOuterRad));
                h = w = int(2.0*SkyOuterRad);
                painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

                // Draw star # for this star

                painter.setPen(Qt::GlobalColor::yellow);
                if (sptr->standardStar != nullptr) {
                    painter.drawText((starX)*curZoom, (starY)*curZoom, sptr->standardStar->AUID);
                } else if (strlen(sptr->starID) > 0) {
                    painter.drawText((starX)*curZoom, (starY)*curZoom, sptr->starID);
                } else {
                    sprintf(text, "%d", starNum+1);
                     painter.drawText((starX)*curZoom, (starY)*curZoom, sptr->starID);
                }

                sptr = sptr->next;
                starNum++;
            }
            break;
        case ASTROMETRYWINDOWIMAGE:
            sptr = astrometryWindow->MarkedStarList;
            while (sptr != nullptr) {

                // Draw "+" at star

                astrometryWindow->FrameToPicture(int(round(sptr->x)), int(round(sptr->y)), &starX, &starY, light);
                astrometryWindow->FrameToPicture(int(round(sptr->x-5.0)), int(round(sptr->y-5.0)), &x1, &y1, light);
                astrometryWindow->FrameToPicture(int(round(sptr->x+5.0)), int(round(sptr->y+5.0)), &x2, &y2, light);
                painter.drawLine(starX*curZoom, y1*curZoom, starX*curZoom, y2*curZoom);
                painter.drawLine(x1*curZoom,starY*curZoom, x2*curZoom, starY*curZoom);

                // Draw star # for this star

                sprintf(text, "%d", starNum+1);
                painter.drawText((starX+5)*curZoom, (starY+5)*curZoom, text);

                sptr = sptr->next;
                starNum++;
            }
            break;
    case CURRENTFOCUSIMAGEWINDOW:

        sptr = autoFocusCalDialog->markedStarList;
        while (sptr != nullptr) {

            // Draw "+" at star

            autoFocusCalDialog->FrameToPicture(int(round(sptr->x)), int(round(sptr->y)), &starX, &starY, light);
            autoFocusCalDialog->FrameToPicture(int(round(sptr->x-5.0)), int(round(sptr->y-5.0)), &x1, &y1, light);
            autoFocusCalDialog->FrameToPicture(int(round(sptr->x+5.0)), int(round(sptr->y+5.0)), &x2, &y2, light);
            painter.drawLine(starX*curZoom, y1*curZoom, starX*curZoom, y2*curZoom);
            painter.drawLine(x1*curZoom, starY*curZoom, x2*curZoom, starY*curZoom);

            // Draw circle for star aperature

            autoFocusCalDialog->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
            x1 = int(round(x1 - AperRad));
            y1 = int(round(y1 - AperRad));
            h = w = int(2.0*AperRad);
            painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

            // Draw circles for Sky inner & outer rings

            autoFocusCalDialog->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
            x1 = int(round(x1 - SkyInnerRad));
            y1 = int(round(y1 - SkyInnerRad));
            h = w = int(2.0*SkyInnerRad);
            painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

            autoFocusCalDialog->FrameToPicture(int(sptr->x), int(sptr->y), &x1, &y1, light);
            x1 = int(round(x1 - SkyOuterRad));
            y1 = int(round(y1 - SkyOuterRad));
            h = w = int(2.0*SkyOuterRad);
            painter.drawEllipse(x1*curZoom, y1*curZoom, w*curZoom, h*curZoom);

            // Draw star # for this star

            sprintf(text, "%d", starNum+1);
            painter.drawText((starX+5)*curZoom, (starY+5)*curZoom, text);

            sptr = sptr->next;
            starNum++;
        }
        break;
    }
}


void ImageArea::paintEvent(QPaintEvent *event) {

    QPainter painter(this);
    QRect dirtyRect = event->rect();
    painter.drawImage(dirtyRect, DisplayedImage, dirtyRect);
    drawMarkedStars();

    if ((whichWindow == CURRENTIMAGEWINDOW) && currentImageWindow->isROIOn()) {
        drawROIBox();
    }

    if (whichWindow == ASTROMETRYWINDOWCHART) {
        drawChartStars();
    }

    if (whichWindow == SPECTRAIMAGEWINDOW) {
        if (spectraImageWindow->isShowAps()) {
            spectraImageWindow->DrawApsOnImage();
        }
    }
}

void ImageArea::DrawText(int col, int row, char *text) {

    // Draw text on image

    QPainter painter(this);
    QFont plotFont("Helvetica", 8, QFont::Bold);

    painter.setPen(Qt::GlobalColor::red);
    painter.setFont(plotFont);
    painter.drawText(col*curZoom, row*curZoom, text);
}


void ImageArea::DrawRefStars() {

    update();
}


void ImageArea::drawChartStars() {

    int x1, y1, x2, y2, starX, starY, h, w, i, r, delYear, imageYear;
    int degs, arcmins, hours, mins;
    double arcsecs, secs;
    double minMag, maxMag;
    double magScale, mag, ra, dec;
    char text[80];
    double CenterRA, CenterDEC, PixelScale;
//    double MinRA, MaxRA, MinDEC, MaxDEC, FieldWidthHours, FieldHeightDegs;
    double MinRA, MinDEC, MaxDEC, FieldWidthHours, FieldHeightDegs;
    int fullw, fullh, pictboxfullw, pictboxfullh;
    OBJECT objectInfo;
    QPainter painter(this);

    // Get "rough" RA & DEC of image center & size

    if (plateSolution.status == 0) {
        CenterRA = ccd->Image.plateSolution.FieldCenterRA;
        CenterDEC = ccd->Image.plateSolution.FieldCenterDEC;
        PixelScale = ccd->Image.plateSolution.PixelScale;
    } else if (GetObjectInfo(ccd->Image.ObjectName, &objectInfo)) {
        sscanf(objectInfo.ra, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &CenterRA);
        sscanf(objectInfo.dec, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
        ConvertDMStoDEC(degs, arcmins, arcsecs, &CenterDEC);
        PixelScale = ccd->Image.plateSolution.PixelScale;
    } else {
        CenterRA = ccd->Image.plateSolution.InitFieldCenterRA;
        CenterDEC = ccd->Image.plateSolution.InitFieldCenterDEC;
        PixelScale = ccd->Image.plateSolution.PixelScale;
    }
    fullw = ccd->Image.light_frame.w;
    fullh = ccd->Image.light_frame.h;
    FieldWidthHours = PixelScale*fullw / 3600.0 / 15.0 / cos(CenterDEC*DEG2RAD);
    FieldHeightDegs = PixelScale*fullh / 3600.0;
    MinRA = CenterRA - FieldWidthHours / 2.0;
    if (MinRA < 0.0) MinRA += 24.0;
    if (MinRA > 24.0) MinRA -= 24.0;
//    MaxRA = MinRA + FieldWidthHours;
//    if (MaxRA > 24.0) MaxRA -= 24.0;
    MinDEC = CenterDEC - FieldHeightDegs / 2.0;
    if (MinDEC < -90.0) MinDEC = -90.0;
    if (MinDEC > 90.0) MinDEC = 90.0;
    MaxDEC = MinDEC + FieldHeightDegs;
    if (MaxDEC > 90.0) MaxDEC = 90.0;
    if (MinDEC >= MaxDEC) MinDEC = MaxDEC - FieldHeightDegs;

    // Update reference stars chart positions

    pictboxfullw = width();
    pictboxfullh = height();
    refStars.ChartXScale = FieldWidthHours / pictboxfullw;
    refStars.ChartYScale = FieldHeightDegs / pictboxfullh;
    refStars.ChartMinRA = MinRA;
    refStars.ChartMinDEC = MinDEC;
    sscanf(ccd->Image.light_frame.UTDATE, "%4d", &imageYear);
    delYear = imageYear - 2000;
    for (i = 0; i < refStars.numStars; i++) {
        ra = refStars.RA[i] + (refStars.ProperMotionRA[i] * delYear) / 3600.0 * 24.0 / 360.0;
        dec = refStars.DEC[i] + (refStars.ProperMotionDEC[i] * delYear) / 3600.0;
        refStars.x[i] = pictboxfullw - int((ra - refStars.ChartMinRA) / refStars.ChartXScale);
        refStars.y[i] = pictboxfullh - int((dec - refStars.ChartMinDEC) / refStars.ChartYScale);
        if ((refStars.x[i] < 0) || (refStars.x[i] > pictboxfullw) ||
            (refStars.y[i] < 0) || (refStars.y[i] > pictboxfullh)) {
            refStars.x[i] = -999;
            refStars.y[i] = -999;
        }
    }

    // Find range of magnitudes

    minMag = 999.0;
    maxMag = -999.0;
    for (i = 0; i < refStars.numStars; i++) {
        if (refStars.Mag[i] < minMag)
            minMag = refStars.Mag[i];
        if (refStars.Mag[i] > maxMag)
            maxMag = refStars.Mag[i];
    }
    magScale = 10.0 / (maxMag - minMag);

    // Plot stars and indicate if they are marked

    for (i=0; i<refStars.numStars; i++) {
        starX = refStars.x[i];
        starY = refStars.y[i];
        if (starX >= 0) {
            h = w = int(magScale*(maxMag - refStars.Mag[i])) + 1;
            if (h < 1) h = w = 1;
            if (h > 10) h = w = 10;
//            painter.setPen(Qt::GlobalColor::black);
//            painter.setBrush(Qt::GlobalColor::black);
            painter.setPen(Qt::GlobalColor::white);
            painter.setBrush(Qt::GlobalColor::white);
            painter.drawEllipse(starX-w/2, starY-h/2, w, h);
            if (refStars.Marked[i]) {
                x1 = int(round(starX - 5.0));
                y1 = int(round(starY - 5.0));
                x2 = int(round(starX + 5.0));
                y2 = int(round(starY + 5.0));
                painter.setPen(Qt::GlobalColor::red);
                painter.drawLine(starX, y1, starX, y2);
                painter.drawLine(x1, starY, x2, starY);
            }
        }
    }

    // Draw legend of star magnitudes

    x1 = int(width()*0.8);
    y1 = int(height()*0.925);
    h = int(height()*0.075);
    w = int(width()*0.2);
    painter.setPen(Qt::GlobalColor::green);
    painter.drawRect(x1, y1, w, h);

    for (i = 1; i <= 5; i++) {
        starX = int(x1 + 0.2*i*w - 0.1*w);
        starY = int(y1 + 0.25*h);
        mag = maxMag - 0.2*(i-1)*(maxMag-minMag);
        r = int(magScale*(maxMag - mag)) + 1;
        painter.drawEllipse(starX-r/2, starY-r/2, r, r);
        sprintf(text, "%5.1f", mag);
        painter.drawText(int(starX-0.1*w), int(starY+0.4*h), text);
    }

    // Indicate which stars used in plate solution

    for (i=0; i<plateStars.numStars; i++) {
        starX = width() - int((plateStars.RA[i] - (refStars.ChartMinRA-0.0025))/refStars.ChartXScale);
        starY = height() - int((plateStars.DEC[i] - refStars.ChartMinDEC) / refStars.ChartYScale);
        if ((starX >= 0) && (starX < pictboxfullw) && (starY >= 0) && (starY < pictboxfullh)) {
            sprintf(text, "%d", i+1);
            painter.setPen(Qt::GlobalColor::red);
            painter.drawText(starX, starY, text);
        }
    }
    return;

}


void ImageArea::resizeEvent(QResizeEvent *event) {


    if (width() > DisplayedImage.width() || height() > DisplayedImage.height()) {
        int newWidth = qMax(width() + 128, DisplayedImage.width());
        int newHeight = qMax(height() + 128, DisplayedImage.height());
        resizeImage(&DisplayedImage, QSize(newWidth, newHeight));
        update();
    }
    QWidget::resizeEvent(event);
}


void ImageArea::resizeImage(QImage *image, const QSize &newSize) {

    if (image->size() == newSize)
        return;

    QImage newImage(newSize, QImage::Format_RGB888);
//    newImage.fill(qRgb(255, 255, 255));
    newImage.fill(qRgb(128, 128, 128));
    QPainter painter(&newImage);
    painter.drawImage(QPoint(0, 0), *image);
    *image = newImage;
}


void ImageArea::print() {

}


void ImageArea::FlipImageHorizontal() {

//    QTransform transform;

    image = image.flipped(Qt::Horizontal);
    DisplayedImage = image.scaled(image.width()*curZoom, image.height()*curZoom, Qt::KeepAspectRatio, Qt::FastTransformation);
    update();
}


void ImageArea::FlipImageVertical() {

    image = image.flipped(Qt::Vertical);
    DisplayedImage = image.scaled(image.width()*curZoom, image.height()*curZoom, Qt::KeepAspectRatio, Qt::FastTransformation);
    update();
}


void ImageArea::wheelEvent(QWheelEvent *event) {

    int delta = event->angleDelta().y();
    int x = event->position().x()/curZoom;
    int y = event->position().y()/curZoom;
    int frameX, frameY;
    double newZoom;
    char Message[200];

    if (delta == 0) return;

    if (delta > 0) { // Zoom in
        newZoom = curZoom + 0.1;
    } else {
        newZoom  = curZoom - 0.1;
    }

    currentImageWindow->PictureToFrame(x, y, &frameX, &frameY, &ccd->Image.light_frame);
    this->zoomImage(newZoom, frameX, frameY);
    sprintf(Message, "*** Info - Zoom is now = %lf", newZoom);
    mainWindow->StatusPrint(Message);
}


double ImageArea::GetCurrentZoom() {

    return curZoom;
}

void ImageArea::ZoomToROI(QRect *rect) {

    DisplayedImage = image.copy(*rect);
    currentImageWindow->SetScrollAreaCenterPoint(0, 0, DisplayedImage.width(), DisplayedImage.height(), curZoom);
    update();
}


void ImageArea::drawROIBox() {

    if (whichWindow == CURRENTIMAGEWINDOW) {
        if (currentImageWindow->isROIOn() && drawROIBoxes) {
            QPainter painter(this);
            painter.setPen(Qt::red);
            painter.drawRect(ROIBox);
        }
    }
}


void ImageArea::ClearROIBox() {

    ROIBox.setWidth(0);
    ROIBox.setHeight(0);
}


QRect ImageArea::GetROIBox() {

    return ROIBox;
}
