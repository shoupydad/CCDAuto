#ifndef GUIDEFRAMEWINDOW_H
#define GUIDEFRAMEWINDOW_H

#include <QDialog>

namespace Ui {
class GuideFrameWindow;
}

class GuideFrameWindow : public QDialog
{
    Q_OBJECT

public:
    explicit GuideFrameWindow(QWidget *parent = nullptr);
    ~GuideFrameWindow();

private:
    Ui::GuideFrameWindow *ui;
};

#endif // GUIDEFRAMEWINDOW_H
