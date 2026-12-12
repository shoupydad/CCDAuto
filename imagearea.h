#ifndef IMAGEAREA_H
#define IMAGEAREA_H

#include <QObject>
#include <QWidget>

class ImageArea : public QWidget
{
    Q_OBJECT

public:
    ImageArea(QWidget *parent = nullptr);

    void setImage(QImage *image);
    void zoomImage(double zoom, int x, int y);
    void FlipImageHorizontal();
    void FlipImageVertical();
    void SetWhichWindow(int whichWindow);
    void DrawRefStars();
    double GetCurrentZoom();
    void ZoomToROI(QRect *rect);
    void ClearROIBox();
    QRect GetROIBox();
    void DrawPixel(int x, int y, QColor color);
    void drawChartStars();
    void DrawText(int row, int col, char *text);

public slots:
    void clearImage();
    void print();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void resizeImage(QImage *image, const QSize &newSize);
    void drawMarkedStars();
    void drawROIBox();
    bool modified;
    bool drawROIBoxes;
    QRect ROIBox;
    int myPenWidth;
    int whichWindow;
    QColor myPenColor;
    QImage image;
    QImage DisplayedImage;
    double curZoom;
    QPoint firstPointLeftButton;
    QPoint lastPointLeftButton;
    QPoint firstPointRightButton;
    QPoint lastPointRightButton;
    bool leftButtonDown;
    bool rightButtonDown;
};

#endif
