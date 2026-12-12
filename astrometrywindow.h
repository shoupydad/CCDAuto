#ifndef ASTROMETRYWINDOW_H
#define ASTROMETRYWINDOW_H

#include <QDialog>
#include "types.h"

namespace Ui {
class AstrometryWindow;
}

class AstrometryWindow : public QDialog
{
    Q_OBJECT

public:
    explicit AstrometryWindow(int fullw, int fullh, QWidget *parent = nullptr);
    ~AstrometryWindow();

    QImage *Image;
    QImage *StarChartImage;
    bool ImageIsFlippedVertical;
    bool ImageIsFlippedHorizontal;
    bool ChartIsFlippedVertical;
    bool ChartisFlippedHorizontal;
    STAR *MarkedStarList;
    char PlateSolutionFileName[500];
    int  AstrometryMode;  // 0 - not set, 1 = Manual (old), 1 = Auto (astrometry.net)

    void SetImageImage(QImage *imagePtr);
    void SetScrollAreaSize(int whichImage, int width, int height);
    void SetScrollAreaCenterPoint(int whichWindow, int x, int y, int imageWidth, int imageHeight, double curZoom);
    void SetStarChartImage(QImage *imagePtr);
    void ClearMarkedStarList();
    void FlipImageIfRequested();
    void ShowThisWindow();
    void HideThisWindow();
    void DrawRefStars();
    void SetObjectFWHMLabel(const char *text);
    void SetObjectRALabel(const char *text);
    void SetObjectDECLabel(const char *text);
    void SetObjectXLabel(const char *text);
    void GetObjectXLabel(char *text, size_t len);
    void SetObjectYLabel(const char *text);
    void GetObjectYLabel(char *text, size_t len);
    void SetObjectMaxLabel(const char *text);
    void SetObjectMagLabel(const char *text);
    void SetStarRALabel(const char *text);
    void GetStarRALabel(char *text, size_t len);
    void SetStarDECLabel(const char *text);
    void GetStarDECLabel(char *text, size_t len);
    void SetStarMagLabel(const char *text);
    void GetStarMagLabel(char *text, size_t len);
    void MarkStar(STAR *star);
    void UnmarkStar(double x, double y);
    void ClearImageFlippedCheckBoxes();
    void SetSolutionStatusLabel(const char *text);
    void SetALabel(const char *text);
    void SetBLabel(const char *text);
    void SetCLabel(const char *text);
    void SetDLabel(const char *text);
    void SetELabel(const char *text);
    void SetFLabel(const char *text);
    void SetScaleLabel(const char *text);
    void SetNumStarsLabel(const char *text);
    void SetImageCurrentPositionRALabel(const char *text);
    void SetImageCurrentPositionDECLabel(const char *text);
    void SetImageCurrentPositionXLabel(const char *text);
    void SetImageCurrentPositionYLabel(const char *text);
    void SetChartCurrentPositionRALabel(const char *text);
    void SetChartCurrentPositionDECLabel(const char *text);
    int GetChartWidth();
    int GetChartHeight();
    void SetCurrentSolutionErrEstLabel(const char *text);
    void PictureToFrame(int pictX, int pictY, int *frameX, int *frameY, FRAME *light);
    void FrameToPicture(int frameX, int frameY, int *pictX, int *pictY, FRAME *light);

private slots:
    void on_CloseButton_clicked();

    void on_InitializeSettingsButton_clicked();

    void on_ComputeSolutionsButton_clicked();

    void on_MatchButton_clicked();

    void on_UnmatchButton_clicked();

    void on_ResetStarsButton_clicked();

    void on_ClearMarkedStarsButton_clicked();

    void on_AssignPreviousButton_clicked();

    void on_FlipVertCheckbox_stateChanged(int arg1);

    void on_FlipHoriCheckBox_stateChanged(int arg1);

    void on_ImageFlipVertCheckbox_stateChanged(int arg1);

    void on_ImageFlipHoriCheckBox_stateChanged(int arg1);

    void on_ChartFlipVertCheckbox_stateChanged(int arg1);

    void on_ChartFlipHoriCheckBox_stateChanged(int arg1);

//    void on_ScaleToFitCheckBox_clicked();

    void on_ScaleToFitCheckBox_clicked(bool checked);

    void on_ScaleToFitChartCheckBox_clicked(bool checked);

    void on_SaveToFileButton_clicked();

    void on_LoadFromFileButton_clicked();

private:
    Ui::AstrometryWindow *ui;
    double prevZoom;
    double prevScrollXPos, prevScrollYPos;
};

#endif // ASTROMETRYWINDOW_H
