#include "guideframewindow.h"
#include "ui_guideframewindow.h"

GuideFrameWindow::GuideFrameWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::GuideFrameWindow)
{
    ui->setupUi(this);
}

GuideFrameWindow::~GuideFrameWindow()
{
    delete ui;
}
