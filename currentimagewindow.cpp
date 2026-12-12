#include "currentimagewindow.h"
#include "ui_currentimagewindow.h"
#include <stdlib.h>
#include "definelistdialog.h"
#include "types.h"
#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

CurrentImageWindow::CurrentImageWindow(int fullw, int fullh, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CurrentImageWindow)
{
    ui->setupUi(this);
    this->setWindowFlags(this->windowFlags() & ~Qt::WindowStaysOnTopHint);

    Image = new QImage(fullw, fullh, QImage::Format_RGB888);
    MarkedStarList = nullptr;

    ui->scrollArea->setBackgroundRole(QPalette::Dark);
    ui->scrollArea->setVisible(true);
    ui->scrollAreaWidgetContents->resize(fullw, fullh);
    ui->scrollAreaWidgetContents->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    ui->CurrentImageArea->setMouseTracking(true);
    ui->CurrentImageArea->setGeometry(0, 0, Image->width(), Image->height());
    ROIOn = false;
    ui->ROIOnCheckBox->setChecked(false);
    ROIBox.setWidth(0);
    ROIBox.setHeight(0);
}

CurrentImageWindow::~CurrentImageWindow()
{
    delete ui;
}

void CurrentImageWindow::on_CloseButton_clicked() {

    hide();
}


void CurrentImageWindow::on_HistButton_clicked() {

    if (histogramPlotWindow == nullptr)
        histogramPlotWindow = new HistogramPlotWindow();
    histogramPlotWindow->ShowTheWindow(ccd);
}

void CurrentImageWindow::on_ApplyButton_clicked()
{

}

void CurrentImageWindow::on_ExposeButton_clicked() {

    ExposeSingleFrame(CURRENTIMAGEWINDOW);
}

void CurrentImageWindow::on_DefineListButton_clicked() {

    if (defineListDialog == nullptr)
        defineListDialog = new DefineListDialog();

    defineListDialog->ShowTheDialog();
}

void CurrentImageWindow::on_MeasureListButton_clicked() {

//    bool success;

    currentImageWindow->ClearMarkedStarList();
    updateListStars(&ccd->Image, CurrentStarList);
//    success = updateListStars(&ccd->Image, CurrentStarList);
//    if (! success) return;
    measureListStars(&ccd->Image, CurrentStarList);
}

void CurrentImageWindow::on_PhotometrySettingsButton_clicked() {

    if (photometrySettingsDialog == nullptr)
        photometrySettingsDialog = new PhotometrySettingsDialog();

    SetPhotometrySettingsDialogValues();
    photometrySettingsDialog->ShowTheDialog();
}

void CurrentImageWindow::on_ClearMarksButton_clicked() {

    ClearMarkedStarList();
}

void CurrentImageWindow::on_CenterButton_clicked() {

    int xStar, yStar, xMidPix, yMidPix;
    double curRA, curDEC, delRA, delDEC, newRA, newDEC;
    char buffer[80], Message[200];

    // DEBUG moved all code to a do routine

    doCenterStar();

    // Check if linked to scope

    if (! mainWindow->mount.IsConnected()) {
        mainWindow->StatusPrint("*** Warning - Can't center object, link to scope first. (on_CenterButton_clicked)");
        return;
    }

    // Get current scope position

    if (! mainWindow->mount.getRADEC(&curRA, &curDEC)) {
        mainWindow->StatusPrint("*** Warning - Can't get current scope position. (on_CenterButton_clicked)");
        return;
    }

    // Compute how far to move scope in RA & DEC and then new position

        // Get current selected star in image

    GetStellarPSFX(buffer, sizeof(buffer));
    sscanf(buffer, "%d", &xStar);
    GetStellarPSFY(buffer, sizeof(buffer));
    sscanf(buffer, "%d", &yStar);

        // compute how far from image center is star in degs & hours

    xMidPix = ccd->Image.light_frame.w/2;
    yMidPix = ccd->Image.light_frame.h/2;

    delRA = (xStar - xMidPix) * plateSolution.PixelScale*(ccd->Image.light_frame.binning+1) / 15.0 / 3600.0;
    delDEC = (yStar - yMidPix) * plateSolution.PixelScale*(ccd->Image.light_frame.binning+1) / 3600.0;

    sprintf(Message, "*** Info - RA & DEC offsets are %6.1lf ', %6.1lf '", delRA*15.0*60.0, delDEC*60.0);
    mainWindow->StatusPrint(Message);

        // compute rough estimate of this star's ra & dec

    if (mainWindow->IsOTAEast()) {
        newRA = curRA + delRA;
        newDEC = curDEC + delDEC;
    } else {
        newRA = curRA + delRA;
        newDEC = curDEC + delDEC;
    }

    // Slew scope to new position

    if (! mainWindow->mount.SlewTo(newRA, newDEC)) {
        sprintf(Message, "*** Warning - Error occurred while slewing to new position: %lf ', %lf '", newRA, newDEC);
        mainWindow->StatusPrint(Message);
    }

}

void CurrentImageWindow::on_AutoFocusButton_clicked() {

    if (autoFocusCalDialog == nullptr) {
        autoFocusCalDialog = new AutoFocusCalDialog(ccd->Image.light_frame.w, ccd->Image.light_frame.h);
    }

    autoFocusCalDialog->ShowThisWindow();

}

void CurrentImageWindow::on_ROIOnCheckBox_clicked(bool checked) {

    if (! checked) {
        ROIBox = ui->CurrentImageArea->GetROIBox();
        ui->CurrentImageArea->setImage(Image);
    }
    ROIOn = checked;
}


void CurrentImageWindow::on_FlipVerticalCheckBox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;
    if (ui->FlipVerticalCheckBox->isChecked()) {
        if (! ImageIsFlippedVertical) {
            ui->CurrentImageArea->FlipImageVertical();
            ImageIsFlippedVertical = true;
        }
    } else {
        if (ImageIsFlippedVertical) {
            ui->CurrentImageArea->FlipImageVertical();
            ImageIsFlippedVertical = false;
        }
    }
}


void CurrentImageWindow::on_FlipHorizontalCheckBox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;
    if (ui->FlipHorizontalCheckBox->isChecked()) {
        if (! ImageIsFlippedHorizontal) {
            ui->CurrentImageArea->FlipImageHorizontal();
            ui->CurrentImageArea->update();
            ImageIsFlippedHorizontal = true;
        }
    } else {
        if (ImageIsFlippedHorizontal) {
            ui->CurrentImageArea->FlipImageHorizontal();
            ui->CurrentImageArea->update();
            ImageIsFlippedHorizontal = false;
        }
    }
}


void CurrentImageWindow::SetImage(QImage *imagePtr) {

//    QImage ImageRotated = imagePtr->transformed(QTransform().rotate(90.0));
    ui->CurrentImageArea->setImage(imagePtr);

    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->scrollArea->width()-14;
    int imageWidth = Image->width();

    if (ui->ScaleToFitCheckBox->isChecked()) {
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = -1.0; // keep current zoom factor
        x = y = -1;
    }

    ui->CurrentImageArea->zoomImage(zoomFactor, x, y);

}


void CurrentImageWindow::SetCurrentPixelX(const char *text) {

    ui->CurrentPixelXLabel->setText(text);
}


void CurrentImageWindow::SetCurrentPixelY(const char *text) {

    ui->CurrentPixelYLabel->setText(text);
}


void CurrentImageWindow::SetCurrentPixelValue(const char *text) {

    ui->CurrentPixelValueLabel->setText(text);
}

void CurrentImageWindow::SetImageCurrentPositionRALabel(const char *text) {

    ui->CurrentRALabel->setText(text);
}
void CurrentImageWindow::SetImageCurrentPositionDECLabel(const char *text) {

    ui->CurrentDECLabel->setText(text);
}

void CurrentImageWindow::SetCurrentImageMin(const char *text) {

    ui->CurrentImageMinLabel->setText(text);
}


void CurrentImageWindow::SetCurrentImageMax(const char *text) {

    ui->CurrentImageMaxLabel->setText(text);
}


void CurrentImageWindow::SetCurrentImageAve(const char *text) {

    ui->CurrentImageAveLabel->setText(text);
}


void CurrentImageWindow::SetSkyFlux(const char *text) {

    ui->SkyFluxLabel->setText(text);
}


void CurrentImageWindow::SetStarFlux(const char *text) {

    ui->StarFluxLabel->setText(text);
}


void CurrentImageWindow::SetDisplayBgnd(int background) {

    ui->DisplayBgndSpinBox->setValue(background);
}

void CurrentImageWindow::SetDisplayGamma(double gamma) {

    ui->DisplayGammaSpinBox->setValue(gamma);
}


void CurrentImageWindow::SetDisplayRange(int range) {

    ui->DisplayRangeSpinBox->setValue(range);
}


void CurrentImageWindow::ClearMarkedStarList() {

    STAR *sptr, *next;
    sptr = CurrentImageWindow::MarkedStarList;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    CurrentImageWindow::MarkedStarList = nullptr;
    ui->CurrentImageArea->update();
    if (defineListDialog == nullptr)
        defineListDialog = new DefineListDialog();
    defineListDialog->currentStarNum = 0;

    return;
}


void CurrentImageWindow::FlipImageIfRequested() {

    return;
}


void CurrentImageWindow::ShowThisWindow() {

    ui->CurrentImageArea->SetWhichWindow(CURRENTIMAGEWINDOW);
    this->show();
}


void CurrentImageWindow::HideThisWindow() {

    this->hide();
}


void CurrentImageWindow::GetDisplayBngd(int *background) {

    *background = ui->DisplayBgndSpinBox->value();
}


void CurrentImageWindow::GetDisplayRange(int *range) {

    *range = ui->DisplayRangeSpinBox->value();
}


void CurrentImageWindow::GetDisplayGamma(double *value) {

    *value = ui->DisplayGammaSpinBox->value();
}


void CurrentImageWindow::SetStellarPSFX(const char *text) {

    ui->StellarPSFXLabel->setText(text);
}


void CurrentImageWindow::SetStellarPSFY(const char *text) {

    ui->StellarPSFYLabel->setText(text);
}


void CurrentImageWindow::SetStellarPSFMax(const char *text) {

    ui->StellarPSFMaxLabel->setText(text);
}


void CurrentImageWindow::SetStellarPSFFWHM(const char *text) {

    ui->StellarPSFFWHMLabel->setText(text);
}


void CurrentImageWindow::SetStellarPSFChiSq(const char *text) {

    ui->StellarPSFChiSqLabel->setText(text);
}


bool CurrentImageWindow::isPSFPlotChecked() {

    return ui->PSFPlotCheckBox->isChecked();
}

void CurrentImageWindow::MarkStar(STAR *star) {

    STAR *newptr, *sptr, *prev;

    newptr = (STAR *) malloc(sizeof(STAR));
    if (newptr == nullptr)
        return;
    memcpy(newptr, star, sizeof(STAR));
    newptr->next = newptr->prev = nullptr;
    prev = nullptr;
    sptr = CurrentImageWindow::MarkedStarList;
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
        CurrentImageWindow::MarkedStarList = newptr;
    } else {
        prev->next = newptr;
    }

    ui->CurrentImageArea->update();
    return;
}

void CurrentImageWindow::UnmarkStar(double x, double y) {

    STAR *sptr, *prev;

    sptr = CurrentImageWindow::MarkedStarList;
    prev = nullptr;
    while (sptr != nullptr) {
        if ((abs(sptr->x-x)<1.0) && (abs(sptr->y-y)<1.0)) {
            if (prev == nullptr)
                CurrentImageWindow::MarkedStarList = sptr->next;
            else
                prev->next = sptr->next;
            free(sptr);
            CurrentImageWindow::repaint();
            return;
        } else {
            prev = sptr;
            sptr = sptr->next;
        }
    }
    return;
}


void CurrentImageWindow::GetStellarPSFX(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFXLabel->text()), len);
}


void CurrentImageWindow::GetStellarPSFY(char *text, size_t len ) {

    strncpy(text, qPrintable(ui->StellarPSFYLabel->text()), len);
}


void CurrentImageWindow::GetStellarPSFMax(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFMaxLabel->text()), len);
}


void CurrentImageWindow::GetStellarPSFFWHM(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StellarPSFFWHMLabel->text()), len);
}


void CurrentImageWindow::GetSkyFlux(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SkyFluxLabel->text()), len);
}


void CurrentImageWindow::GetStarFlux(char *text, size_t len) {

    strncpy(text, qPrintable(ui->StarFluxLabel->text()), len);
}


void CurrentImageWindow::GetPhotometryMag(char *text, size_t len) {

    strncpy(text, qPrintable(ui->PhotometryMagLabel->text()), len);
}


void CurrentImageWindow::SetPhotometryMag(const char *text) {

    ui->PhotometryMagLabel->setText(text);
}

void CurrentImageWindow::SetStellarPSFRA(const char *text) {

    ui->StellarPSFRALabel->setText(text);
}


void CurrentImageWindow::SetStellarPSFDEC(const char *text) {

    ui->StellarPSFDECLabel->setText(text);
}


void CurrentImageWindow::PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light) {

//    *frameY = pictX;
//    *frameX = pictY;

    if (ui->FlipVerticalCheckBox->isChecked())
        *frameY = pictY;
    else
        *frameY = light->h - pictY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *frameX = light->w - pictX;
    else
        *frameX = pictX;

}


void CurrentImageWindow::FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light) {

    if (ui->FlipVerticalCheckBox->isChecked())
        *pictY = frameY;
    else
        *pictY = light->h - frameY;

    if (ui->FlipHorizontalCheckBox->isChecked())
        *pictX = light->w - frameX;
    else
        *pictX = frameX;

}


void CurrentImageWindow::on_DisplayGammaSpinBox_valueChanged(double gamma) {

    if (gamma > 0.0)
        UpdateImage();
}


void CurrentImageWindow::on_DisplayBgndSpinBox_valueChanged(int arg1) {

    if (arg1 > 0)
        UpdateImage();
}


void CurrentImageWindow::on_DisplayRangeSpinBox_valueChanged(int arg1) {

    if (arg1 > 0)
        UpdateImage();
}


void CurrentImageWindow::on_SpectraButton_clicked() {

    this->hide();
    if (spectraImageWindow == nullptr) {
        spectraImageWindow = new SpectraImageWindow(ccd->Image.light_frame.w, ccd->Image.light_frame.h);
    }

    spectraImageWindow->ShowThisWindow();
}

void CurrentImageWindow::on_ScaleToFitCheckBox_clicked(bool checked) {

    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->scrollArea->width()-14;
    int imageWidth = Image->width();

    if (checked) {
        prevZoom = ui->CurrentImageArea->GetCurrentZoom();
        prevScrollXPos = (ui->scrollArea->horizontalScrollBar()->value() + ui->scrollArea->width()/2)*prevZoom;
        prevScrollYPos = (Image->height() - ui->scrollArea->verticalScrollBar()->value() - ui->scrollArea->height()/2)*prevZoom;
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = prevZoom;
        x = prevScrollXPos;
        y = prevScrollYPos;
    }

    ui->CurrentImageArea->zoomImage(zoomFactor, x, y);

}

void CurrentImageWindow::SetScrollAreaSize(int width, int height) {

    ui->scrollAreaWidgetContents->resize(width, height);
}


void CurrentImageWindow::SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom) {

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

void CurrentImageWindow::on_DebugButton_clicked() {

    char Message[500];
    int scrollHPos = ui->scrollArea->horizontalScrollBar()->value();
    int scrollVPos = ui->scrollArea->verticalScrollBar()->value();
    sprintf(Message, "*** DEBUG - scrollPos: (%i,%i)", scrollHPos, scrollVPos);
    mainWindow->StatusPrint(Message);
}


bool CurrentImageWindow::isROIOn() {

    return ROIOn;
}


void CurrentImageWindow::on_AstrometryManualButton_clicked() {

    mainWindow->UsingAstrometryNet = false;
    ShowAstrometryWindow();
}


void CurrentImageWindow::on_AstrometryAutoButton_clicked() {

    mainWindow->UsingAstrometryNet = true;
    doPlateSolutionAstrometryNet();
}

