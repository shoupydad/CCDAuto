#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>

#include "defines.h"
//#include "currentimagewindow.h"
#include "instrumentcontroller.h"
#include "mount.h"
#include "sxpress.h"
#include "asicamera.h"
#include "zwoeaf.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    QTimer *mainTimer;

    bool myAppExit();
    bool QueryYesNo(const char *question);
    void StatusPrint(char const *text);

    void SetCCDTempText(const char *text);
    void SetCCDStatusText(const char *text);
    void SetCCDCoolerPowerText(const char *text);
    void SetCurrentSeriesStatusLabel(const char *text);
    void SetSequenceNumberLabel(const char *text);
    void SetExposureNumberLabel(const char *text);
    void SetSeriesFileNameLabel(const char *text);
    void SetTimeToSeriesEndLabel(const char *text);
    void SetTimeToNextExposureLabel(const char *text);
    void SetCCDFilterLabel(const char *text);
    void SetUTLabel(const char *text);
    void SetLocalLabel(const char *text);
    void SetMJDLabel(const char *text);
    void SetLSTLabel(const char *text);
    void GetLSTLabel(char *text, int len);
    void SetCurrentImageExposeLabel(const char *text);
    void SetCurrentImageWhichCCDLabel(const char *text);
    void SetCurrentImageBinningLabel(const char *text);
    void SetCurrentImageFrameSizeLabel(const char *text);
    void SetCurrentImageFileNameLabel(const char *text);
    void SetCurrentImageObjectNameLabel(const char *text);
    void SetCurrentImageDirectoryLabel(const char *text);
    void SaveImage(bool as);
    void SetInstrumentSelectorPortButtons(int port);
    void SetDomeAzimuthLabel(const char *text);
    void SetRALabel(const char *text);
    void SetDECLabel(const char *text);
    void SetAziLabel(const char *text);
    void SetAltLabel(const char *text);
    void SetHALabel(const char *text);
    void SetFocusPosLabel(const char *text);
    void SetFocusTempLabel(const char *text);
    void SetFocusSerialLabel(const char *text);
    void SetDomeLinkedLabel(const char *text);
    void SetDomeShutterLabel(const char *text);
    void SetDomeConnectLabel(const char *text);
    void SetDomeParkedLabel(const char *text);
    void SetSpectrographWavelengthLabel(const char *text);
    void SetSpectrographSourceLabel(const char *text);
    bool SetACOutletName(int outletNum, const char *name);
    char *GetACOutletName(int outletNum);
    bool SetISPortName(int portNum, const char *name);
    char *GetISPortName(int portNum);
    bool IsOTAEast();
    bool IsOTAWest();
    void SetScopeStatusLabel(const char *text);
    bool OpenAndCalibrateImage();
    bool OpenImage();
    STANDARDSTAR *loadAAVSOFieldStars(double RA, double DEC, int FOV, double limitMag, char *format, char *special);

    Mount mount;
    OBSERVATORY Observatory;
    SCOPEINFO ScopeInfo;
    INSTRUMENTSELECTORSETTINGS ISSettings;
    SPECTROGRAPHSETTINGS SPSettings;
    FOCUSERSETTINGS FocuserSettings;
    InstrumentController *instrumentController;
    SXpress *sxpress;
    ASICamera *asiCamera;
    ZwoEAF *zwoEAFFocuser;
    bool DontUpdateMount;
    bool DontUpdateCCD;
    bool DontUpdateDome;
    bool DontUpdateTime;
    bool DontUpdateInstrumentController;
    bool DontUpdateFocuser;
    QJsonObject standardFieldJSon;
    STANDARDSTAR *standardStarHead;
    STANDARDSTAR *targetStarHead;
    bool GotAAVSOResponse;
    TRANSCOEFF transCoeff;
    AIRMASS airMass;
    bool UsingAstrometryNet;
    char DefinedCameraNames[CAMERA_MODELS_DEFINED::LAST+1][CAMERA_NAME_SIZE];

private slots:
    void on_actionExit_triggered();

    void on_actionOpen_triggered();

    void on_actionShow_Current_Image_triggered();

    void updateStatusInfo();

    void on_actionEstablish_Link_Imaging_triggered();

    void on_actionClose_Link_Imaging_triggered();

    void on_actionTemp_Reg_On_Imaging_triggered();

    void on_actionTemp_Reg_Off_Imaging_triggered();

    void onNetworkReply(QNetworkReply* reply);

    void on_actionExpose_Single_Frame_triggered();

    void on_actionCameras_triggered();

    void on_actionExpose_Bias_Frames_triggered();

    void on_actionExpose_Dark_Frames_triggered();

    void on_actionExpose_Flat_Frames_triggered();

    void on_actionB_blue_triggered();

    void on_actionV_green_triggered();

    void on_actionR_red_triggered();

    void on_actionI_Infrared_triggered();

    void on_actionH_H_alpha_triggered();

    void on_actionG_Grating_triggered();

    void on_actionC_Clear_or_Empty_triggered();

    void on_actionExpose_Series_Frames_triggered();

    void on_SeriesPauseResumePushButton_clicked();

    void on_SeriesStopButton_clicked();

    void on_actionOpen_Calibrate_triggered();

    void on_actionView_Edit_Object_List_triggered();

    void on_actionSave_triggered();

    void on_actionSave_As_triggered();

    void on_actionObservatory_triggered();

    void on_OpenObsPushButton_clicked();

    void on_CloseObsPushButton_clicked();

    void on_DomeAllStopPushButton_clicked();

    void on_ScopeSlewNButton_clicked();

    void on_ScopeSlewSButton_clicked();

    void on_ScopeSlewEButton_clicked();

    void on_ScopeSlewWButton_clicked();

    void on_DomeGoButton_clicked();

    void on_DomeLinkCheckBox_stateChanged(int state);

    void on_actionOpen_Mirror_Covers_triggered();

    void on_actionClose_Mirror_Covers_triggered();

    void on_actionPark_Scope_triggered();

    void on_actionLink_To_Scope_triggered();

    void on_actionUnlink_From_Scope_triggered();

    void on_actionInitialize_Scope_triggered();

    void on_actionInitialize_FW_triggered();

    void on_actionShow_Photometry_Plot_triggered();

    void on_actionOpen_Shutter_triggered();

    void on_actionClose_Shutter_triggered();

    void on_actionSend_Dome_Home_triggered();

    void on_actionSlew_Scope_triggered();

    void on_actionEstablish_Link_Spectro_triggered();

    void on_actionClose_Link_Spectro_triggered();

    void on_actionTemp_Reg_On_Spectro_triggered();

    void on_actionTemp_Reg_Off_Spectro_triggered();

    void on_actionSet_Wavelength_triggered();

    void on_actionTurn_on_Source_triggered();

    void on_actionTurn_Off_Source_triggered();

    void on_actionSet_AC_Outlet_Usage_triggered();

    void on_PowerUp1CheckBox_clicked();

    void on_PowerUp2CheckBox_clicked();

    void on_PowerUp3CheckBox_clicked();

    void on_PowerUp4CheckBox_clicked();

    void on_PowerUp5CheckBox_clicked();

    void on_PowerUp6CheckBox_clicked();

    void on_actionConnect_triggered();

    void on_actionDisconnect_triggered();

    void on_actionSet_Instr_Sel_Port_Assigns_triggered();

    void on_actionReset_CCD_triggered();

    void on_actionOn_Off_Ask_Save_Image_triggered();

    void on_actionOn_Off_Image_Progress_triggered();

    void on_actionOn_Off_Debug_Mode_triggered();

    void on_actionShow_Spectra_Image_triggered();

    void on_actionFocuserConnect_triggered();

    void on_actionFocuserDisconnect_triggered();

    void on_actionFocuserAdjust_triggered();

    void on_DomeStopButton_clicked();

    void on_ISPort1RadioButton_toggled(bool checked);

    void on_ISPort2RadioButton_toggled(bool checked);

    void on_ISPort3RadioButton_toggled(bool checked);

    void on_ISPort4RadioButton_toggled(bool checked);

    void on_actionConnect_To_Instr_Controller_triggered();

    void on_actionDisconnect_From_Inst_Controller_triggered();

    void on_ISPort1RadioButton_clicked(bool checked);

    void on_ISPort2RadioButton_clicked(bool checked);

    void on_ISPort3RadioButton_clicked(bool checked);

    void on_ISPort4RadioButton_clicked(bool checked);

    void on_ClearStatusLogButton_clicked();

    void on_actionPhotometry_Transforms_triggered();

    void on_actionApply_Transforms_triggered();

    void on_actionCorrect_Image_Files_triggered();

    void on_actionCalibrate_Images_triggered();

    void on_actionSort_Images_On_Quality_triggered();

    void on_actionAnalyze_Focus_Data_triggered();

    void on_actionLoad_Photometry_Transforms_triggered();

    void on_actionTransform_Diff_Phot_triggered();

    void on_actionCalibrate_Instrument_Selector_triggered();

    void on_actionUnpark_Dome_triggered();

    void on_actionPark_Dome_triggered();

    void on_actionSet_Image_Orientation_triggered();

    void on_actionExpose_Spectra_Frames_triggered();

    void on_actionExpose_Spectra_Cal_Frames_triggered();

private:
    Ui::MainWindow *ui;
    bool StatusPrintBusy;
    char ACOutletNames[NUM_AC_OUTLETS][MAX_LENGTH_AC_OUTLET_NAME];
    char ISPortNames[NUM_IS_PORTS][MAX_LENGTH_IS_PORT_NAME];


protected:
    void closeEvent(QCloseEvent *event) override;
};

#endif // MAINWINDOW_H
