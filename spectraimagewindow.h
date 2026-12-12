#ifndef SPECTRAIMAGEWINDOW_H
#define SPECTRAIMAGEWINDOW_H

#include <QDialog>
#include <qcustomplot.h>
#include <QLineSeries>
#include <QChart>
#include <QChartGlobal>
#include <QValueAxis>
#include "types.h"

#define SPECTRAWINDOW_GRAPHTYPE_NOGRAPH -1
#define SPECTRAWINDOW_GRAPHTYPE_APPEAKS 0
#define SPECTRAWINDOW_GRAPHTYPE_CALAPS 1
#define SPECTRAWINDOW_GRAPHTYPE_OBJAPS 2
#define SPECTRAWINDOW_GRAPHTYPE_CALCONTSPECTRA 3
#define SPECTRAWINDOW_GRAPHTYPE_CALBLSPECTRA 4
#define SPECTRAWINDOW_GRAPHTYPE_OBJSPECTRA 5
#define SPECTRAWINDOW_GRAPHTYPE_DISP_VS_ORDER 6
#define SPECTRAWINDOW_GRAPHTYPE_LAMBDA0_VS_ORDER 7

namespace Ui {
class SpectraImageWindow;
}

class SpectraImageWindow : public QDialog
{
    Q_OBJECT

public:
    explicit SpectraImageWindow(int fullw, int fullh, QWidget *parent = nullptr);
    ~SpectraImageWindow();

    QImage *Image;
    QImage DisplayedImage;
    bool ImageIsFlippedVertical;
    bool ImageIsFlippedHorizontal;
    int LastMouseDownX;
    int LastMouseDownY;
    QRect ROIBox;

    void ShowThisWindow();
    void HideThisWindow();
    void SetDisplayBgnd(int background);
    void GetDisplayBngd(int *background);
    void SetDisplayRange(int range);
    void GetDisplayRange(int *range);
    void SetDisplayGamma(double gamma);
    void GetDisplayGamma(double *gamma);
    void SetImageMin(const char *text);
    void SetImageMax(const char *text);
    void SetImageAve(const char *text);
    void SetImage(QImage *imagePtr);
    void SetScrollAreaSize(int width, int height);
    void PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light);
    void FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light);
    void SetPixelX(const char *text);
    void SetPixelY(const char *text);
    void SetPixelValue(const char *text);
    void SetXAxisLabel(const char *label);
    void SetYAxisLabel(const char *label);
    void SetTitle(const char *title);
    void SetDataSeriesName(const char *name);
    void SetFitSeriesName(const char *name);
    void SetXAxisRange(double xMin, double xMax);
    void SetYAxisRange(double yMin, double yMax);
    void SetGraphType(int type);
    int  GetGraphType();
    void SetApertureNum(int apNum);
    int  GetApertureNum();
    void SetFitParms(double *parms, int numParms);
    void SetOrderFitParms(double *parms, int numParms);
    void SetFitOrder(int order);
    int  GetFitOrder();
    void SetOrderFitOrder(int order);
    int  GetOrderFitOrder();
    void SetFitChiSq(double chiSq);
    void SetOrderFitChiSq(double chiSq);
    void ResetRanges();
    void UpdateChart();
    void SetChiSq(const char *text);
    void SetBgnd(const char *text);
    void ClearSeries();
    void ClearDataSeries();
    void ClearFitSeries();
    void SetScrollAreaCenterPoint(int x, int y, int imageWidth, int imageHeight, double curZoom);
    bool isROIOn();
    bool ExtractEchelleContAp();
    bool ExtractEchelleBLAp();
    bool ExtractAp();
    bool FindEchelleAps();
    bool FindAp();
    void InitFindApGraphs();
    void InitFitApGraphs();
    void InitSpectraGraphs();
    void InitDispersionGraphs();
    void InitDataResidualsGraphs();
    void AddGraphPoint1(double x, double y, double yErr, int whichGraph);
    void AddGraphPoint2(double x, double y, double yErr, int whichGraph);
    void AddGraphPoint3(double x, double y, double yErr, int whichGraph);
    void drawApPeakLabels();
    void sortApPeaks();
    bool findMin(int *list, int start, int length, int *min, int *iAtMin);
    void sortIDLines();
    void drawIDLineLabels();
    void PlotCurrentGraph();
    void plotSpectra(SPECTRA *sPtr, int apNum);
    void plotAPPeaks();
    void plotAPs(APERTURE *aPtr, int apNum);
    bool FitIDLineProfile(double *x, double *y, int nPts, double *Peak, double *pos, double *width);
    bool CalcIDLineMeanFWHM(double *x, double *y, int nPts, double *Peak, double *pos, double *fwhm);
    bool isShowAps();
    void DrawApsOnImage();

private slots:
    void on_CloseButton_clicked();

    void on_FitGaussianButton_clicked();

    void on_SpectraSettingsButton_clicked();

    void on_FitDispersionButton_clicked();

    void on_IDLineButton_clicked();

    void on_ExposeButton_clicked();

    void on_ScaleToFitCheckBox_clicked();

    void on_FindApButton_clicked();

    void on_ExtractApButton_clicked();

    void on_DisplayBgndSpinBox_valueChanged(int arg1);

    void on_DisplayRangeSpinBox_valueChanged(int arg1);

    void on_DisplayGammaSpinBox_valueChanged(double arg1);

    void contextMenuRequest(QPoint pos);

    void mousePress(QMouseEvent* mEvent);

    void deleteAperture();
    void setApertureWidth();
    void moveAperture();
    void addAperture();
    void deleteAllAps();

    void deleteLine();
    void addLine();
    void deleteAllLines();
    void listAllLines();

    void on_savePushButton_clicked();

    void on_LoadPushButton_clicked();

    void on_FitPushButton_clicked();

    void on_ApertureNumSpinBox_valueChanged(int arg1);

    void on_GraphTypeComboBox_currentIndexChanged(int index);

    void on_LoadLineListPushButton_clicked();

    void on_PlotPixelRadioButton_clicked(bool checked);

    void on_PlotWavelengthRadioButton_clicked(bool checked);

    void on_ShowApsPushButton_clicked();

    void on_ShowApsCheckBox_stateChanged(int arg1);

private:
    Ui::SpectraImageWindow *ui;
    QCPErrorBars *apErrorBars;
    QCPErrorBars *spErrorBars;
    QCPErrorBars *diErrorBars;
    char xAxisLabel[160];
    char yAxisLabel[160];
    double dataXMin, dataXMax;
    double dataYMin, dataYMax;
    bool ROIOn;
    double scaleFactor;
    int savedScrollXPos, savedScrollYPos;
    double prevZoom;
    int prevScrollXPos, prevScrollYPos;
    int numPeaksFound;
    int peaksFoundX[MAX_NUM_ECHELLE_APERATURES], peaksFoundY[MAX_NUM_ECHELLE_APERATURES];
    int lowerXOffset[MAX_NUM_ECHELLE_APERATURES], upperXOffset[MAX_NUM_ECHELLE_APERATURES];
    int pixVals[MAX_NUM_AP_POINTS];
    int xVals[MAX_NUM_AP_POINTS];
    int numPixVals;
    int XCenter, YCenter;
    QCPTextElement *Title;
    int whichGraphIsDisplayed;
    int apIndex;
    int lineNum;
    QPoint selectedPos;
    int currentAperaturePlotted;
    bool ShowApsOnImage;
};

#endif // SPECTRAIMAGEWINDOW_H
