#ifndef PHOTOMETRYTRANSFORMSDIALOG_H
#define PHOTOMETRYTRANSFORMSDIALOG_H

#include <QDialog>
#include "qcustomplot.h"
#include "defines.h"
#include "types.h"

namespace Ui {
class PhotometryTransformsDialog;
}

class PhotometryTransformsDialog : public QDialog
{
    Q_OBJECT

    void AddDataPointData(int whichPlot, double x, double y, double yErr);
    void AddDataPointFit(int whichPlot, double x, double y);
    void SetXAxisLabel(int whichPlot, const char *label);
    void SetYAxisLabel(int whichPlot, const char *label);
    void ComputeColorTransforms();
    void SetFitK(int whichPlot, double K, double err);
    void SetFitb(int whichPlot, double b, double err);
    void SetChiSqDOF(int whichPlot, double chisq, int dof);
    void SetFitKPLabel(int whichPlot, double KP, double err);
    void SetFitBPLabel(int whichPlot, double BP, double err);
    void SetBColorChiSqDOF(double chisq, int dof);
    void SetColorFitTLabel(double T, double err);
    void SetColorFitZLabel(double Z, double err);
    void SetColorChiSqDOFLabel(double chiSq, int dof);
    void SetFitZPColorLabel(int whichPlot, double ZPColor, double ZPColorErr);
    void SetFitZPLabel(int whichPlot, double ZP, double ZPErr);
    void SetFitZPChiSqLabel(int whichPlot, double chiSq, int dof);
    void SetStarAUIDList(INSTRUMENTSTAR *isPtr);
    void InitGraphs();
    void InitMagvsAMGraphs();
    void InitKvsColorGraphs();
    void InitZeroPointGraphs();
    void InitColorTransformGraphs();
    void InitCorrectedMagResidGraphs();
    bool CollectPhotometry(PHOTOMETRYPOINT *pPtr, PHOTOMETRYSET *photSet);
    bool FitAirMassCoefficients(INSTRUMENTSTAR *sPtr, PHOTOMETRYSET *photSet);
    bool FitAirMassCoefficientsDiff(DIFFSTAR *sPtr, PHOTOMETRYSET *photSet);
    bool FitKValsVSColor();
    bool FitKValsVSColorDiff(DIFFPHOTSET *setPtr);

public:
    explicit PhotometryTransformsDialog(QWidget *parent = nullptr);
    ~PhotometryTransformsDialog();

    void ShowTheDialog();
    bool ComputeAirMassCoeff(CALC_AM_COEFF_METHOD method, INSTRUMENTSTAR *instrumentStarHead);
    bool ComputeAirMassCoeffFromDiff(DIFFPHOTSET *setPtr);
    void SetGraphTabToAMCals();
    void SetGraphTabToAMvsColor();
    void SetGraphTabToColorTransforms();
    void SetGraphTabToZeroPoints();
    void SetGraphTabToCorrectedMagResid();
    bool AreTransformsValid() {return (transCoeff.valid[1] && airMassCoeffs.Valid[1]);}
    TRANSCOEFF *GetTranscoeff() {return &transCoeff;}
    AIRMASS *GetAirMassCoeff() {return &airMassCoeffs;}

private slots:

    void on_CloseButton_clicked();
    void on_SaveButton_clicked();
    void on_ComputeButton_clicked();
    void on_LoadInstrMagButton_clicked();
    void on_StandardFieldComboBox_currentIndexChanged(int index);
    void on_LoadStandardsButton_clicked();
    void on_NextStarButton_clicked();
    void on_DeletePointButton_clicked();
    void on_DeleteStarButton_clicked();
    void on_FinishedButton_clicked();
    void on_AirmassDoneButton_clicked();
    void on_AbortButton_clicked();
    void MagBZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void MagVZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void MagRZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void MagIZeroPointGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void ColorTransformGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void BvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void VvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void RvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void IvsAMGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void BKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void VKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void RKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);
    void IKvsColorGraphClicked(QCPAbstractPlottable *plottable, int dataIndex);

    void on_PrevStarButton_clicked();

    void on_StarAUIDComboBox_editTextChanged(const QString &arg1);

    void on_UndeleteStarButton_clicked();

    void on_StarAUIDComboBox_currentTextChanged(const QString &arg1);

private:

    Ui::PhotometryTransformsDialog *ui;

    INSTRUMENTSTAR *instrumentStarHead;

    TRANSCOEFF transCoeff;
    AIRMASS airMassCoeffs;

    QColor Color[4];
    QCustomPlot *MagvsAM[4];
    QCustomPlot *MagKvsColor[4];
    QCustomPlot *MagZeroPoint[4];
    QCustomPlot *CorrectedMagResid[4];
    QCPErrorBars *MagvsXErrorBars[4];
    QCPErrorBars *MagKvsColorErrorBars[4];
    QCPErrorBars *ColorTransformErrorBars;
    QCPErrorBars *ColorTransformResidErrorBars;
    QCPErrorBars *MagZeroPointErrorBars[4];
    QCPErrorBars *CorrectedMagResidErrorBars[4];
    QCPTextElement *MagvsAMTitle[4];
    QCPTextElement *MagKvsColorTitle[4];
    QCPTextElement *MagZeroPointTitle[4];
    QCPTextElement *ColorTransformTitle;
    QCPTextElement *ColorTransformResidTitle;
    QCPTextElement *CorrectedMagResidTitle[4];

    bool NextStarButtonClicked;
    bool PrevStarButtonClicked;
    bool DeletePointButtonClicked;
    bool DeleteStarButtonClicked;
    bool UndeleteStarButtonClicked;
    bool FinishedButtonClicked;
    bool CloseButtonClicked;
    bool AirmassDoneButtonClicked;
    bool AbortButtonClicked;
    bool NewStarSelected;
    double MagvsAMClicked[MAXNUMPHOTFILTERS][2];
    double KvsColorClicked[MAXNUMPHOTFILTERS][2];
    double BZeroPointXClicked, BZeroPointYClicked;
    double VZeroPointXClicked, VZeroPointYClicked;
    double RZeroPointXClicked, RZeroPointYClicked;
    double IZeroPointXClicked, IZeroPointYClicked;
    double ColorTransformXClicked, ColorTransformYClicked;
    char filterName[4];
    int WhichGraphActive;
    bool Use[MAXNUMPHOTMAGS];

    QColor dataColor;
    QColor fitColor;
};

#endif // PHOTOMETRYTRANSFORMSDIALOG_H
