#ifndef CURRENTIMAGEWINDOW_H
#define CURRENTIMAGEWINDOW_H

#include <QDialog>
#include <QLabel>
#include <QScrollArea>
#include <QPixmap>
#include <QImage>
#include "types.h"

namespace Ui {
class CurrentImageWindow;
}

class CurrentImageWindow : public QDialog
{
    Q_OBJECT

public:
    explicit CurrentImageWindow(int fullw, int fullh, QWidget *parent = nullptr);
    ~CurrentImageWindow();

     QImage *Image;
     bool ImageIsFlippedVertical;
     bool ImageIsFlippedHorizontal;
     STAR *MarkedStarList;
     int LastMouseDownX;
     int LastMouseDownY;
     QRect ROIBox;

     void SetImage(QImage *imagePtr);
     void SetScrollAreaSize(int width, int height);
     void SetCurrentPixelX(const char *text);
     void SetCurrentPixelY(const char *text);
     void SetImageCurrentPositionRALabel(const char *text);
     void SetImageCurrentPositionDECLabel(const char *text);
     void SetCurrentPixelValue(const char *text);
     void SetCurrentImageMin(const char *text);
     void SetCurrentImageMax(const char *text);
     void SetCurrentImageAve(const char *text);
     void SetStellarPSFX(const char *text);
     void GetStellarPSFX(char *text, size_t len);
     void SetStellarPSFY(const char *text);
     void GetStellarPSFY(char *text, size_t len);
     void SetStellarPSFMax(const char *text);
     void GetStellarPSFMax(char *text, size_t len);
     void SetStellarPSFFWHM(const char *text);
     void GetStellarPSFFWHM(char *text, size_t len);
     void SetStellarPSFChiSq(const char *text);
     void GetStellarPSFChiSq(char *text, size_t len);
     void SetStellarPSFRA(const char *text);
     void SetStellarPSFDEC(const char *text);
     void SetStarFlux(const char *text);
     void GetStarFlux(char *text, size_t len);
     void SetSkyFlux(const char *text);
     void GetSkyFlux(char *text, size_t len);
     void SetPhotometryMag(const char *text);
     void GetPhotometryMag(char *text, size_t len);
     void SetDisplayBgnd(int background);
     void GetDisplayBngd(int *background);
     void SetDisplayRange(int range);
     void GetDisplayRange(int *range);
     void SetDisplayGamma(double gamma);
     void GetDisplayGamma(double *gamma);
     void ClearMarkedStarList();
     void FlipImageIfRequested();
     void ShowThisWindow();
     void HideThisWindow();
     bool isPSFPlotChecked();
     void MarkStar(STAR *star);
     void UnmarkStar(double x, double y);
     void PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light);
     void FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light);
     void SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom);
     bool isROIOn();

private slots:
    void on_CloseButton_clicked();

    void on_HistButton_clicked();

    void on_ApplyButton_clicked();

    void on_ExposeButton_clicked();

    void on_DefineListButton_clicked();

    void on_MeasureListButton_clicked();

    void on_PhotometrySettingsButton_clicked();

    void on_ClearMarksButton_clicked();

    void on_CenterButton_clicked();

    void on_AutoFocusButton_clicked();

    void on_FlipVerticalCheckBox_stateChanged(int arg1);

    void on_FlipHorizontalCheckBox_stateChanged(int arg1);

    void on_DisplayGammaSpinBox_valueChanged(double arg1);

    void on_DisplayBgndSpinBox_valueChanged(int arg1);

    void on_DisplayRangeSpinBox_valueChanged(int arg1);

    void on_SpectraButton_clicked();

    void on_DebugButton_clicked();

    void on_ROIOnCheckBox_clicked(bool checked);

    void on_ScaleToFitCheckBox_clicked(bool checked);

    void on_AstrometryManualButton_clicked();

    void on_AstrometryAutoButton_clicked();

private:
    Ui::CurrentImageWindow *ui;
    double scaleFactor;
    bool ROIOn;
    int savedScrollXPos, savedScrollYPos;
    double prevZoom;
    int prevScrollXPos, prevScrollYPos;
};

#endif // CURRENTIMAGEWINDOW_H
