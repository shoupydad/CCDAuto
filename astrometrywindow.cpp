#include "astrometrywindow.h"
#include "ui_astrometrywindow.h"
#include "types.h"
#include "externs.h"
#include "doroutines.h"

extern MainWindow *mainWindow;

AstrometryWindow::AstrometryWindow(int fullw, int fullh, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AstrometryWindow)
{
    ui->setupUi(this);
    Image = new QImage(fullw, fullh, QImage::Format_RGB888);
    StarChartImage = new QImage(fullw, fullh, QImage::Format_RGB888);
    MarkedStarList = nullptr;

    ui->StarChartScrollArea->setBackgroundRole((QPalette::Dark));
    ui->StarChartScrollArea->setVisible(true);
    ui->StarChartScrollAreaWidgetContents->resize(fullw, fullh);
    ui->StarChartScrollAreaWidgetContents->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    ui->StarChartImageArea->setMouseTracking(true);
    ui->StarChartImageArea->setGeometry(0, 0, StarChartImage->width(), StarChartImage->height());

    ui->ImageScrollArea->setBackgroundRole((QPalette::Dark));
    ui->ImageScrollArea->setVisible(true);
    ui->ImageScrollAreaWidgetContents->resize(fullw, fullh);
    ui->ImageScrollAreaWidgetContents->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    ui->ImageImageArea->setMouseTracking(true);
    ui->ImageImageArea->setGeometry(0, 0, Image->width(), Image->height());
}

AstrometryWindow::~AstrometryWindow()
{
    delete ui;
}


void AstrometryWindow::on_CloseButton_clicked() {

    hide();
}


void AstrometryWindow::on_InitializeSettingsButton_clicked() {

    ShowInitializeAstrometryDialog();
    mainWindow->StatusPrint("*** Info - Searching for reference stars...\n");
    usleep(200000);
    loadRefChartAstrometry(&ccd->Image);
}


void AstrometryWindow::ShowThisWindow() {

    ui->ImageImageArea->SetWhichWindow(ASTROMETRYWINDOWIMAGE);
    ui->StarChartImageArea->SetWhichWindow(ASTROMETRYWINDOWCHART);
    this->show();
}


void AstrometryWindow::HideThisWindow() {

    this->hide();
}


void AstrometryWindow::ClearMarkedStarList() {

    STAR *sptr, *next;
    sptr = astrometryWindow->MarkedStarList;
    while (sptr != nullptr) {
        next = sptr->next;
        free(sptr);
        sptr = next;
    }
    astrometryWindow->MarkedStarList = nullptr;
    for (int i=0; i<refStars.numStars; i++) {
        refStars.Marked[i] = false;
    }
    ui->ImageImageArea->update();
    ui->StarChartImageArea->update();

    return;
}


void AstrometryWindow::on_ComputeSolutionsButton_clicked() {

    if (ComputePlateSolution()) {
        ui->StarChartImageArea->update();
    }
}


void AstrometryWindow::on_MatchButton_clicked() {

    int i, hours, degs, mins;
    char buffer[80];
    double ra, dec, x, y, mag;
    double secs;

    GetStarRALabel(buffer, sizeof(buffer));
    sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
    ConvertHMStoRA(hours, mins, secs, &ra);
    GetStarDECLabel(buffer, sizeof(buffer));
    sscanf(buffer, "%d:%d:%lf", &degs, &mins, &secs);
    ConvertDMStoDEC(degs, mins, secs, &dec);
    GetObjectXLabel(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &x);
    GetObjectYLabel(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &y);
    GetStarMagLabel(buffer, sizeof(buffer));
    sscanf(buffer, "%lf", &mag);
//    for (i=0; i<refStars.numStars; i++) {
//        if ((abs(ra-refStars.RA[i]) < RA_COMPARE_DIFF) &&
//                (abs(dec-refStars.DEC[i]) < DEC_COMPARE_DIFF)) {
//            MessageBox("Reference star already used, pick another star", OKAY, true);
//            return;
//        }
//    }
    for (i=0; i<plateStars.numStars; i++) {
        if ((abs(ra-plateStars.RA[i]) < RA_COMPARE_DIFF) &&
                (abs(dec-plateStars.DEC[i]) < DEC_COMPARE_DIFF)) {
            MessageBox("Reference star already used, pick another star", OKAY, true);
            return;
        }
        if ((abs(plateStars.pixelX[i]-x) <= 1.0) && (abs(plateStars.pixelY[i]-y) <= 1.0)) {
            MessageBox("Marked Object already used, pick another object", OKAY, true);
            return;
        }
    }
    i = plateStars.numStars;
    plateStars.pixelX[i] = x;
    plateStars.pixelY[i] = y;
    plateStars.RA[i] = ra;
    plateStars.DEC[i] = dec;
    plateStars.Mag[i] = mag;
    plateStars.numStars++;
    sprintf(buffer, "%d", plateStars.numStars);
    SetNumStarsLabel(buffer);
    ui->StarChartImageArea->DrawRefStars();
}


void AstrometryWindow::on_UnmatchButton_clicked() {

    double ra, dec;
    int i, j, nStars;
    int degs, arcmins, hours, mins;
    double arcsecs, secs;
    char buffer[80];

    GetStarRALabel(buffer, sizeof(buffer));
    sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
    ConvertHMStoRA(hours, mins, secs, &ra);
    GetStarDECLabel(buffer, sizeof(buffer));
    sscanf(buffer, "%d:%d:%lf", &degs, &arcmins, &arcsecs);
    ConvertDMStoDEC(degs, arcmins, arcsecs, &dec);
    nStars = plateStars.numStars;
    for (i=0; i<nStars; i++) {
        if ((abs(ra-plateStars.RA[i]) < RA_COMPARE_DIFF) &&
            (abs(dec-plateStars.DEC[i]) < DEC_COMPARE_DIFF)) {
            UnmarkStar(plateStars.pixelX[i], plateStars.pixelY[i]);
            for (j=i+1; j<plateStars.numStars; j++) {
                plateStars.RA[j-1] = plateStars.RA[j];
                plateStars.DEC[j-1] = plateStars.DEC[j];
                plateStars.Mag[j-1] = plateStars.Mag[j];
                plateStars.pixelX[j-1] = plateStars.pixelX[j];
                plateStars.pixelY[j-1] = plateStars.pixelY[j];
            }
            plateStars.numStars--;
        }
    }
    for (i=0; i<refStars.numStars; i++) {
        if ((abs(ra-refStars.RA[i]) < RA_COMPARE_DIFF) &&
            (abs(dec-refStars.DEC[i]) < DEC_COMPARE_DIFF)) {
            refStars.Marked[i] = false;
            break;
        }
    }
    sprintf(buffer, "%d", plateStars.numStars);
    SetNumStarsLabel(buffer);
    ui->StarChartImageArea->update();
    ui->ImageImageArea->update();
}


void AstrometryWindow::on_ResetStarsButton_clicked() {

    plateStars.numStars = 0;
    SetNumStarsLabel("0");
    ClearMarkedStarList();
    ui->StarChartImageArea->update();
}


void AstrometryWindow::on_ClearMarkedStarsButton_clicked() {

    ClearMarkedStarList();
}


void AstrometryWindow::on_AssignPreviousButton_clicked() {

    doUpdatePlateSolution();
}


void AstrometryWindow::DrawRefStars() {

    ui->StarChartImageArea->DrawRefStars();
}


void AstrometryWindow::SetObjectRALabel(const char *text) {

    ui->SelectedObjectRALabel->setText(text);
}


void AstrometryWindow::SetObjectDECLabel(const char *text) {

    ui->SelectedObjectDECLabel->setText(text);
}


void AstrometryWindow::SetObjectXLabel(const char *text) {

    ui->SelectedObjectXLabel->setText(text);
}


void AstrometryWindow::GetObjectXLabel(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SelectedObjectXLabel->text()), len);
}


void AstrometryWindow::SetObjectYLabel(const char *text) {

    ui->SelectedObjectYLabel->setText(text);
}


void AstrometryWindow::GetObjectYLabel(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SelectedObjectYLabel->text()), len);
}


void AstrometryWindow::SetObjectMaxLabel(const char *text) {

    ui->SelectedObjectMaxLabel->setText(text);
}


void AstrometryWindow::SetObjectMagLabel(const char *text) {

    ui->SelectedObjectMagLabel->setText(text);
}


void AstrometryWindow::SetStarRALabel(const char *text) {

    ui->SelectedStarRALabel->setText(text);
}


void AstrometryWindow::GetStarRALabel(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SelectedStarRALabel->text()), len);
}


void AstrometryWindow::SetStarDECLabel(const char *text) {

    ui->SelectedStarDECLabel->setText(text);
}


void AstrometryWindow::GetStarDECLabel(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SelectedStarDECLabel->text()), len);
}


void AstrometryWindow::SetStarMagLabel(const char *text) {

    ui->SelectedStarMagLabel->setText(text);
}


void AstrometryWindow::GetStarMagLabel(char *text, size_t len) {

    strncpy(text, qPrintable(ui->SelectedStarMagLabel->text()), len);
}


void AstrometryWindow::MarkStar(STAR *star) {

    STAR *newptr, *sptr, *prev;

    newptr = (STAR *) malloc(sizeof(STAR));
    if (newptr == nullptr)
        return;
    newptr->x = star->x;
    newptr->y = star->y;
    newptr->next = nullptr;
    prev = nullptr;
    sptr = MarkedStarList;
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
        MarkedStarList = newptr;
    } else {
        prev->next = newptr;
    }

    ui->ImageImageArea->update();
    return;

}


void AstrometryWindow::UnmarkStar(double x, double y) {

    STAR *sptr, *prev;

    sptr = MarkedStarList;
    prev = nullptr;
    while (sptr != nullptr) {
        if ((abs(sptr->x-x)<1.0) && (abs(sptr->y-y)<1.0)) {
            if (prev == nullptr)
                MarkedStarList = sptr->next;
            else
                prev->next = sptr->next;
            free(sptr);
            repaint();
            return;
        } else {
            prev = sptr;
            sptr = sptr->next;
        }
    }
    return;

}


void AstrometryWindow::ClearImageFlippedCheckBoxes() {

    ui->ImageFlipHoriCheckBox->setChecked(false);
    ui->ImageFlipVertCheckbox->setChecked(false);
}


void AstrometryWindow::SetSolutionStatusLabel(const char *text) {

    ui->CurrentSolutionStatusLabel->setText(text);
}


void AstrometryWindow::SetNumStarsLabel(const char *text) {

    ui->CurrentSolutionNumStarsLabel->setText(text);
}


void AstrometryWindow::SetALabel(const char *text) {

    ui->CurrentSolutionALabel->setText(text);
}


void AstrometryWindow::SetBLabel(const char *text) {

    ui->CurrentSolutionBLabel->setText(text);
}


void AstrometryWindow::SetCLabel(const char *text) {

    ui->CurrentSolutionCLabel->setText(text);
}


void AstrometryWindow::SetDLabel(const char *text) {

    ui->CurrentSolutionDLabel->setText(text);
}


void AstrometryWindow::SetELabel(const char *text) {

    ui->CurrentSolutionELabel->setText(text);
}


void AstrometryWindow::SetFLabel(const char *text) {

    ui->CurrentSolutionFLabel->setText(text);
}


void AstrometryWindow::SetScaleLabel(const char *text) {

    ui->CurrentSolutionScaleLabel->setText(text);
}


void AstrometryWindow::SetImageCurrentPositionRALabel(const char *text) {

    ui->ImageCurrentPositionRALabel->setText(text);
}


void AstrometryWindow::SetImageCurrentPositionDECLabel(const char *text) {

    ui->ImageCurrentPositionDECLabel->setText(text);
}


void AstrometryWindow::SetImageCurrentPositionXLabel(const char *text) {

    ui->ImageCurrentPositionXLabel->setText(text);
}


void AstrometryWindow::SetImageCurrentPositionYLabel(const char *text) {

    ui->ImageCurrentPositionYLabel->setText(text);
}


void AstrometryWindow::SetChartCurrentPositionRALabel(const char *text) {

    ui->ChartCurrentPositionRALabel->setText(text);
}


void AstrometryWindow::SetChartCurrentPositionDECLabel(const char *text) {

    ui->ChartCurrentPositionDECLabel->setText(text);
}


int AstrometryWindow::GetChartWidth() {

    return ui->StarChartImageArea->width();
}


int AstrometryWindow::GetChartHeight() {

    return ui->StarChartImageArea->height();
}


void AstrometryWindow::SetObjectFWHMLabel(const char *text) {

    ui->SelectedObjectFWHMLabel->setText(text);
}


void AstrometryWindow::SetCurrentSolutionErrEstLabel(const char *text) {

    ui->CurrentSolutionErrEstLabel->setText(text);
}


void AstrometryWindow::SetImageImage(QImage *imagePtr) {

    Image = imagePtr;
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


void AstrometryWindow::SetStarChartImage(QImage *imagePtr) {

    StarChartImage = imagePtr;
    ui->StarChartImageArea->setImage(imagePtr);

    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->StarChartScrollArea->width()-14;
    int imageWidth = StarChartImage->width();

    if (ui->ScaleToFitChartCheckBox->isChecked()) {
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = -1.0;  // keep current zoom factor
        x = y = -1;
    }

    ui->StarChartImageArea->zoomImage(zoomFactor, x, y);
}


void AstrometryWindow::PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light) {

    if (ui->ImageFlipVertCheckbox->isChecked())
        *frameY = pictY;
    else
        *frameY = light->h - pictY;

    if (ui->ImageFlipHoriCheckBox->isChecked())
        *frameX = light->w - pictX;
    else
        *frameX = pictX;
}

void AstrometryWindow::FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light) {

    if (ui->ImageFlipVertCheckbox->isChecked())
        *pictY = frameY;
    else
        *pictY = light->h - frameY;

    if (ui->ImageFlipHoriCheckBox->isChecked())
        *pictX = light->w - frameX;
    else
        *pictX = frameX;

}


void AstrometryWindow::on_FlipVertCheckbox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;

}


void AstrometryWindow::on_FlipHoriCheckBox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;
}


void AstrometryWindow::SetScrollAreaSize(int whichImage, int width, int height) {

    switch (whichImage) {
        case ASTROMETRYWINDOWIMAGE:
            ui->ImageScrollAreaWidgetContents->resize(width, height);
            break;
        case ASTROMETRYWINDOWCHART:
            ui->StarChartScrollAreaWidgetContents->resize(width, height);
            break;
    }
}

void AstrometryWindow::SetScrollAreaCenterPoint(int whichImage, int x, int y, int imageWidth, int imageHeight, double curZoom) {

    int viewPortWidth, viewPortHeight;
    int maxScrollX, maxScrollY, scrollXPos, scrollYPos;

    if (whichImage == ASTROMETRYWINDOWIMAGE) {
        viewPortWidth = ui->ImageScrollArea->width();
        viewPortHeight = ui->ImageScrollArea->height();
        maxScrollX = imageWidth - viewPortWidth;
        maxScrollY = imageHeight - viewPortHeight;

        // if x or y < 0, use saved position

        if ((x < 0) || (y < 0)) {
            //        x = savedScrollXPos;
            //        y = savedScrollYPos;
            x = (ui->ImageScrollArea->horizontalScrollBar()->value() + ui->ImageScrollArea->width()/2)*prevZoom;
            y = (Image->height() - ui->ImageScrollArea->verticalScrollBar()->value() - ui->ImageScrollArea->height()/2)*prevZoom;
        } else {
            //        savedScrollXPos = x;
            //        savedScrollYPos = y;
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
    } else if (whichImage == ASTROMETRYWINDOWCHART) {
        viewPortWidth = ui->StarChartScrollArea->width();
        viewPortHeight = ui->StarChartScrollArea->height();
        maxScrollX = imageWidth - viewPortWidth;
        maxScrollY = imageHeight - viewPortHeight;

        // if x or y < 0, use saved position

        if ((x < 0) || (y < 0)) {
            //        x = savedScrollXPos;
            //        y = savedScrollYPos;
            x = (ui->StarChartScrollArea->horizontalScrollBar()->value() + ui->StarChartScrollArea->width()/2)*prevZoom;
            y = (Image->height() - ui->StarChartScrollArea->verticalScrollBar()->value() - ui->StarChartScrollArea->height()/2)*prevZoom;
        } else {
            //        savedScrollXPos = x;
            //        savedScrollYPos = y;
        }

        if (maxScrollX > 0) {
            scrollXPos = x/curZoom-viewPortWidth/2;
            //        scrollXPos = (curZoom-1.0) * x + ui->scrollArea->horizontalScrollBar()->value();
            scrollXPos = qMin(scrollXPos, maxScrollX);
            scrollXPos = qMax(0, scrollXPos);
            ui->StarChartScrollArea->horizontalScrollBar()->setValue(scrollXPos);
        } else {
            ui->StarChartScrollArea->horizontalScrollBar()->setValue(0);
        }

        if (maxScrollY > 0) {
            scrollYPos = (imageHeight-y/curZoom)-viewPortHeight/2;
            //        scrollYPos = (curZoom-1.0) * (imageHeight-y) + ui->scrollArea->verticalScrollBar()->value();
            scrollYPos = qMin(scrollYPos, maxScrollY);
            scrollYPos = qMax(0, scrollYPos);
            ui->StarChartScrollArea->verticalScrollBar()->setValue(scrollYPos);
        } else {
            ui->StarChartScrollArea->verticalScrollBar()->setValue(0);
        }
    }
}


void AstrometryWindow::on_ImageFlipVertCheckbox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;
    if (ui->ImageFlipVertCheckbox->isChecked()) {
        if (! ImageIsFlippedVertical) {
            ui->ImageImageArea->FlipImageVertical();
            ImageIsFlippedVertical = true;
        }
    } else {
        if (ImageIsFlippedVertical) {
            ui->ImageImageArea->FlipImageVertical();
            ImageIsFlippedVertical = false;
        }
    }

}

void AstrometryWindow::on_ImageFlipHoriCheckBox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;
    if (ui->ImageFlipHoriCheckBox->isChecked()) {
        if (! ImageIsFlippedHorizontal) {
            ui->ImageImageArea->FlipImageHorizontal();
            ImageIsFlippedHorizontal = true;
        }
    } else {
        if (ImageIsFlippedHorizontal) {
            ui->ImageImageArea->FlipImageHorizontal();
            ImageIsFlippedHorizontal = false;
        }
    }

}

void AstrometryWindow::on_ChartFlipVertCheckbox_stateChanged(int arg1) {

    Q_UNUSED(arg1);

}

void AstrometryWindow::on_ChartFlipHoriCheckBox_stateChanged(int arg1) {

    if (arg1 == 0) arg1++;

    if (ui->ChartFlipVertCheckbox->isChecked()) {
        if (! ChartIsFlippedVertical) {
            ui->StarChartImageArea->FlipImageVertical();
            ChartIsFlippedVertical = true;
        }
    } else {
        if (ChartIsFlippedVertical) {
            ui->StarChartImageArea->FlipImageVertical();
            ChartIsFlippedVertical = false;
        }
    }
}

void AstrometryWindow::on_ScaleToFitCheckBox_clicked(bool checked) {

    double zoomFactor;
    int x, y;

    // Scale current image to this size

    int viewPortWidth = ui->ImageScrollArea->width()-14;
    int imageWidth = Image->width();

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


void AstrometryWindow::on_ScaleToFitChartCheckBox_clicked(bool checked) {

    double zoomFactor;
    int x, y;

    // Scale current chart to this size

    int viewPortWidth = ui->StarChartScrollArea->width()-14;
    int imageWidth = StarChartImage->width();

    if (checked) {
        prevZoom = ui->StarChartImageArea->GetCurrentZoom();
        prevScrollXPos = (ui->StarChartScrollArea->horizontalScrollBar()->value() + ui->StarChartScrollArea->width()/2)*prevZoom;
        prevScrollYPos = (StarChartImage->height() - ui->StarChartScrollArea->verticalScrollBar()->value() - ui->StarChartScrollArea->height()/2)*prevZoom;
        zoomFactor = double(viewPortWidth)/double(imageWidth);
        x = y = 0;
    } else {
        zoomFactor = prevZoom;
        x = prevScrollXPos;
        y = prevScrollYPos;
    }
    ui->StarChartImageArea->zoomImage(zoomFactor, x, y);
    ui->StarChartImageArea->update();
}


void AstrometryWindow::on_SaveToFileButton_clicked() {

    char buffer[500];
    FILE *fptr;
    char *FileName, Message[300], Prompt[160], dir[200];
    QString fileName;
    QByteArray ba;

    // Prompt for file name & check if exists

    QFileDialog dialog(this, "Save Astrometry Solution File");
    strncpy(dir, DEFAULT_IMAGE_DIRECTORY, sizeof(dir));

    do {
        fileName = QFileDialog::getSaveFileName(this, "Save Astronometry Solution File", dir, "All Files (*.*)");
        ba = fileName.toLocal8Bit();
        FileName = ba.data();

        if (fileName == nullptr)
            return;
        fptr = fopen(FileName, "rb");

        // If file exists ask if user wants to overwrite

        if (fptr != nullptr) {
            fclose(fptr);
            sprintf(Prompt, "File %s exists, overwrite it?", FileName);
            int ret = MessageBox(Prompt, YESNO, false);
            switch (ret) {
                case CANCEL:  // do nothing & return
                    return;
                case YES: // delete file so can write new one
                    remove(FileName);
                    fptr = nullptr;
                    break;
                case NO: // display save file dialog again
                    break;
            }
        }
        if (fptr == nullptr) break;
    } while (true);

    // Open file for writing

    fptr = fopen(FileName, "wb");

    if (fptr == nullptr) {
        sprintf(Message, "Can't open file: %s for writing astrometry solution.\n", FileName);
        MessageBox(Message, OKAY, true);
        return;
    }

    // Write out plate solution

    fwrite(&plateSolution, sizeof(plateSolution), 1, fptr);

    // PLATESOLU *sPtr = &plateSolution;
    // sprintf(buffer, "Soln status: %i\n"
    //                 "Coef: %lf %lf %lf %lf %lf %lf\n"
    //                 "PixelScale: %lf\n"
    //                 "ErrorEst: %lf\n"
    //                 "FieldCenter: %lf %lf\n"
    //                 "InitFieldCenter: %lf %lf\n",
    //                 sPtr->status,
    //                 sPtr->coeffs[0], sPtr->coeffs[1], sPtr->coeffs[2],
    //                 sPtr->coeffs[3], sPtr->coeffs[4], sPtr->coeffs[5],
    //                 sPtr->PixelScale, sPtr->ErrorEst,
    //                 sPtr->FieldCenterRA, sPtr->FieldCenterDEC,
    //                 sPtr->InitFieldCenterRA, sPtr->InitFieldCenterDEC);
    // fputs(buffer, fptr);

    // Write out plate & reference stars so we can apply offset shifts

    fwrite(&refStars, sizeof(refStars), 1, fptr);
    fwrite(&plateStars, sizeof(plateStars), 1, fptr);

    fclose(fptr);
    sprintf(buffer, "*** Info - Wrote astrometry solution to file: %s\n", FileName);
    mainWindow->StatusPrint(buffer);
}


void AstrometryWindow::on_LoadFromFileButton_clicked() {

    // Get file name to load from...

    QFileDialog dialog(this, "Open astrometry solution File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open astrometry solution file", DEFAULT_IMAGE_DIRECTORY, "Data (*.dat)");
    QByteArray ba = fileName.toLocal8Bit();
    char *FileName = ba.data();

    strncpy(PlateSolutionFileName, FileName, sizeof(PlateSolutionFileName));
    loadPlateSolution(FileName);
}

