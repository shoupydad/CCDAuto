#ifndef MYCHARTVIEW_H
#define MYCHARTVIEW_H
#include <QChartView>

//QT_CHARTS_USE_NAMESPACE

class MyChartView: public QChartView
{
    Q_OBJECT

public:
    MyChartView(QWidget *parent);

    void setImage(QImage *image);
    void FlipImageHorizontal();
    void FlipImageVertical();
    void SetWhichWindow(int whichWindow);
    void DrawRefStars();

public slots:

//    void clearImage();
//    void print();

protected:

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
//    void paintEvent(QPaintEvent *event) override;
//    void resizeEvent(QResizeEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:

    void resizeImage(QImage *image, const QSize &newSize);
    void drawMarkedStars();
    void drawChartStars();
    bool modified;
    int myPenWidth;
    int whichWindow;
    QColor myPenColor;
    QImage image;
    QPoint firstPointLeftButton;
    QPoint lastPointLeftButton;
    QPoint firstPointRightButton;
    QPoint lastPointRightButton;
    QRectF  zoomArea;
    int xMin, xMax;
    int xMinG, xMaxG;
    int zoomXMin, zoomXMax;
    int zoomYMin, zoomYMax;
};

#endif // MYCHARTVIEW_H




