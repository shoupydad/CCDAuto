#ifndef AUTOFOCUSCALDIALOG_H
#define AUTOFOCUSCALDIALOG_H

#include <QDialog>
#include "qcustomplot.h"

#include "types.h"


namespace Ui {
class AutoFocusCalDialog;
}

class AutoFocusCalDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AutoFocusCalDialog(int fullw, int fullh, QWidget *parent = nullptr);
    ~AutoFocusCalDialog();

    QImage *Image;
    bool ImageIsFlippedVertical;
    bool ImageIsFlippedHorizontal;
    STAR *markedStarList;
    int LastMouseDownX;
    int LastMouseDownY;
    QRect ROIBox;

    void SetImage(QImage *imagePtr);
    void SetScrollAreaSize(int width, int height);
    void SetCurrentPixelX(const char *text);
    void SetCurrentPixelY(const char *text);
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
    void MarkStar(double x, double y);
    void UnmarkStar(double x, double y);
    void PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light);
    void FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light);
    void InitGraphs();
    void AddGraphPoint(double x, double y, double yErr, int whichGraph);
    void on_ROIOnCheckBox_clicked(bool checked);
    bool isROIOn();
    void SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom);

    // For debugging

    int curFocusPosDebug;
    int centerFocusPosDebug;
    bool Debugging;

private slots:
    void on_CloseButton_clicked();

    void on_SettingsButton_clicked();

    void on_StartButton_clicked();

    void on_AbortButton_clicked();

    void on_ScaleToFitCheckBox_clicked(bool checked);

private:
    Ui::AutoFocusCalDialog *ui;
    double scaleFactor;
    bool ROIOn;
    int savedScrollXPos, savedScrollYPos;
    double prevZoom;
    int prevScrollXPos, prevScrollYPos;

    QCPErrorBars *errorBars;
    bool Abort;
};

#endif // AUTOFOCUSCALDIALOG_H
