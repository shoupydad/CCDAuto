#include "getgraphrangedialog.h"
#include "ui_getgraphrangedialog.h"

GetGraphRangeDialog::GetGraphRangeDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::GetGraphRangeDialog)
{
    ui->setupUi(this);
}


GetGraphRangeDialog::~GetGraphRangeDialog()
{
    delete ui;
}


bool GetGraphRangeDialog::GetGraphRange(double *minX, double *maxX, double *minY, double *maxY) {

    // Set dialog parms to current graph range

    ui->NewHoriMinDoubleSpinBox->setValue(*minX);
    ui->NewHoriMaxDoubleSpinBox->setValue(*maxX);
    ui->NewVertMinDoubleSpinBox->setValue(*minY);
    ui->NewVertMaxDoubleSpinBox->setValue(*maxY);

    // show dialog

    int ret = exec();

    if (ret == DialogCode::Accepted) {
        *minX = ui->NewHoriMinDoubleSpinBox->value();
        *maxX = ui->NewHoriMaxDoubleSpinBox->value();
        *minY = ui->NewVertMinDoubleSpinBox->value();
        *maxY = ui->NewVertMaxDoubleSpinBox->value();
        return true;
    }

    return false;
}

void GetGraphRangeDialog::on_MainButtonBox_clicked(QAbstractButton *button) {

    if ((QPushButton *)button == ui->MainButtonBox->button(QDialogButtonBox::Ok)) {

    }
}
