#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkAccessManager>
#include <QJsonObject>
#include <QMessageBox>
#include <QTimer>
#include <qfiledialog.h>
#include <stdio.h>
#include "currentimagewindow.h"
#include "queryrdialog.h"
#include "camerasettingsdialog.h"
#include "biasframesettingsdialog.h"
#include "darkframesettingsdialog.h"
#include "externs.h"
#include "doroutines.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->StatusLogTextEdit->setReadOnly(true);
    currentImageWindow = nullptr;
    instrumentController = new InstrumentController();
    sxpress = new SXpress();
    asiCamera = new ASICamera();
//    roboFocuser = new RoboFocuser();
//    zwoEAFFocuser = new ZwoEAF();
    mainTimer = new QTimer(this);
    connect(mainTimer, SIGNAL(timeout()), this, SLOT(updateStatusInfo()));
    mainTimer->start(1000);
    DontUpdate = false;
    DontUpdateCCD = false;
    DontUpdateDome = false;
    DontUpdateTime = false;
    DontUpdateMount = false;
    DontUpdateFocuser = false;
    SettingISCheckBoxBySoftware = false;
    DontUpdateInstrumentController = false;
    currentImageWindow = nullptr;
    astrometryWindow = nullptr;
    progressDialog = nullptr;
    queryRDialog = nullptr;
    guidingProgressDialog = nullptr;
    pickAlignStarDialog = nullptr;
    photometryPlotWindow = nullptr;
    dataPlotWindow = nullptr;
    defineListDialog = nullptr;
    photometrySettingsDialog = nullptr;
    openCalibrateDialog = nullptr;
    aavsoPhotoDialog = nullptr;
    objectListDialog = nullptr;
    initializeAstrometryDialog = nullptr;
    singleSettingsDialog = nullptr;
    cameraSettingsDialog = nullptr;
    biasFrameSettingsDialog = nullptr;
    darkFrameSettingsDialog = nullptr;
    flatFrameDialog = nullptr;
    seriesSettingsDialog = nullptr;
    histogramPlotWindow = nullptr;
    observatorySettingsDialog = nullptr;
    getGraphRangeDialog = nullptr;
    editACOutletNamesDialog = nullptr;
    editInstrumentSelectorPortsDialog= nullptr;
    slewScopeDialog = nullptr;
    correctImageFilesDialog = nullptr;
    autoFocusCalDialog = nullptr;
    autoFocusSettingsDialog = nullptr;
    analyzeFocusDataDialog = nullptr;
    standardFieldParmsDialog = nullptr;
    ui->OTAEastRadioButton->setChecked(true);
    MapFilterToIndex[(int)('B'-'A')] = B_FILTER_INDEX;  // Build quick lookup table from filter to index;
    MapFilterToIndex[(int)('V'-'A')] = V_FILTER_INDEX;
    MapFilterToIndex[(int)('R'-'A')] = R_FILTER_INDEX;
    MapFilterToIndex[(int)('I'-'A')] = I_FILTER_INDEX;

    // Setup some dialogs that are almost always used.

    yesNoDialog = new YesNoDialog();
    okayDialog = new OkayDialog();
    progressDialog = new ProgressDialog();

    standardStarHead = nullptr;

    // Setup defined camera models

    for (int i=0; i<CAMERA_MODELS_DEFINED::LAST; i++) {
        switch (i) {
            case CAMERA_MODELS_DEFINED::ZWO_ASI2600MM:
                strncpy(DefinedCameraNames[i], ZWO_ASI2600MM_NAME, CAMERA_NAME_SIZE);
                break;
            case CAMERA_MODELS_DEFINED::SBIG_STF_8300U:
                strncpy(DefinedCameraNames[i], SBIG_STF_8300_NAME, CAMERA_NAME_SIZE);
                break;
            case CAMERA_MODELS_DEFINED::STARLIGHT_XPRESS_SX694:
                strncpy(DefinedCameraNames[i], STARLIGHTXPRESS_SX694_NAME, CAMERA_NAME_SIZE);
                break;
            case CAMERA_MODELS_DEFINED::ZWO_ASI220MM_MINI:
                strncpy(DefinedCameraNames[i], ZWO_ASI220MM_MINI_NAME, CAMERA_NAME_SIZE);
                break;
        }
    }



    //    mount = new Mount();

}


MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::closeEvent (QCloseEvent *event) {

    if (! myAppExit()) {
        event->ignore();
    } else {
        event->accept();
    }
}


void MainWindow::on_actionExit_triggered()
{
//    if (!myAppExit())
//        return;
//    else
        QApplication::quit();

}


bool MainWindow::myAppExit() {

    int answer;
    FILE *fptr;
    char message[240];

    /* If image active and not saved, ask if save wanted */

    if (ccd->Image.light_frame.active && (! ccd->Image.saved)) {
        answer = MessageBox("Current Image not saved, want to save it?", YESNO, true);
        if (answer == CANCEL)
            return false;
        if (answer == YES) {
            SaveImage(false);
        }
    }

    // If still linked/connected to devices, ask if want to unlink/disconnect

        // CCD

    if (ccd->Linked) {
        if (QueryYesNo("CCD is still linked.  Want to unlink it?")) {
            establish_link(ccd, false);  // close link
        }
    }

        // Dome

    if (indiClient->isDomeConnected(INDI_DOME_NAME)) {
        if (QueryYesNo("Dome is still connected.  Want to disconnect it?")) {
            indiClient->DisconnectFromDome(INDI_DOME_NAME);  // close connection
        }
    }

        // Focuser

    if (indiClient->isFocuserConnected(INDI_FOCUSER_NAME)) {
        if (QueryYesNo("Focuser is still connected.  Want to disconnect it?")) {
            indiClient->DisconnectFromFocuser(INDI_FOCUSER_NAME);  // close connection
        }
    }

        // Mount

    if (mount.IsConnected()) {
        if (QueryYesNo("Mount is still linked.  Want to unlink it?")) {
            mount.disconnect();  // close link
        }
    }

    // If any devices are still on, ask user if they should be turned off

        // Mount

    if (ui->PowerUp1CheckBox->isChecked()) {
        if (QueryYesNo("Mount is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(1);
        }
    }

        // IMaging CCD

    if (ui->PowerUp2CheckBox->isChecked()) {
        if (QueryYesNo("Imaging CCD is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(2);
        }
    }

        // Dome

    if (ui->PowerUp3CheckBox->isChecked()) {
        if (QueryYesNo("Dome is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(3);
        }
    }

        // Spectrograph CCD

    if (ui->PowerUp4CheckBox->isChecked()) {
        if (QueryYesNo("Spectrograh CCD is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(4);
        }
    }

        // Flats light

    if (ui->PowerUp5CheckBox->isChecked()) {
        if (QueryYesNo("Flats light is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(5);
        }
    }

        // Dome light

    if (ui->PowerUp6CheckBox->isChecked()) {
        if (QueryYesNo("Dome light is still on.  Want to turn it off?")) {
            instrumentController->ACTurnOff(6);
        }
    }

    // Instrument controller

    if (instrumentController->isConnected()) {
        if (QueryYesNo("Instrument Controller is still connected.  Want to disconnect it?")) {
            instrumentController->Disconnect();  // close connection
        }
    }

    // Save auto focus settings

    fptr = fopen(DEFAULT_AUTOFOCUS_SETTINGS_FILENAME, "w");
    if (fptr == nullptr) {
        sprintf(message, "*** Warning - can't write auto focus settings file: %s (ExitMenuItem)",
                DEFAULT_AUTOFOCUS_SETTINGS_FILENAME);
        MessageBox(message, OKAY, true);
    } else {
        fprintf(fptr, "%d  // offset from current to starting position\n",
                autoFocusSettings.startOffsetFromCurrent);
        fprintf(fptr, "%d  // offset from current to ending position\n",
                autoFocusSettings.endOffsetFromCurrent);
        fprintf(fptr, "%d  // number of frames to average per point\n", autoFocusSettings.numFramesPerPosition);
        fprintf(fptr, "%d  // Calibration run focus step size\n", autoFocusSettings.focuserInterval);
        fclose(fptr);
    }

    // Save focuser settings

    fptr = fopen(FOCUSER_SETTINGS_FILENAME, "w");
    if (fptr == nullptr) {
        sprintf(message, "*** Warning - can't write focuser settings file: %s (ExitMenuItem)",
                FOCUSER_SETTINGS_FILENAME);
        MessageBox(message, OKAY, true);
    } else {
        for (int i=0; i<FocuserSettings.numFocusPositions; i++) {
            fprintf(fptr, "%d %5.1f :%s\n", FocuserSettings.FocusPositionValues[i], FocuserSettings.FocusPositionTemps[i],
                    FocuserSettings.FocusPositionNames[i]);
        }
        fclose(fptr);
    }
    // Save AC Outlet settings

    fptr = fopen(ACOUTLET_SETTINGS_FILENAME, "w");
    if (fptr != nullptr) {
        for (int i=0; i<NUM_AC_OUTLETS; i++) {
            fprintf(fptr, "%s\n", GetACOutletName(i+1));
        }
        fclose(fptr);
    }

    // Save Instrument Selector settings

    fptr = fopen(INSTRUMENTSELECTOR_SETTINGS_FILENAME, "w");
    if (fptr != nullptr) {
        for (int i=0; i<NUM_IS_PORTS; i++) {
            fprintf(fptr, "%s\n", GetISPortName(i+1));
        }
        fclose(fptr);
    }

    if (! QueryYesNo("Sure you want to exit?"))
        return false;

    this->mainTimer->stop();
    return true;
}


bool MainWindow::QueryYesNo(const char *question) {

    const QMessageBox::StandardButton ret
            = QMessageBox::warning(this, tr("CCDAuto"),
                                   tr(question),
                                   QMessageBox::Yes | QMessageBox::No);

    return (ret == QMessageBox::Yes);
}


void MainWindow::on_actionOpen_triggered() {

    OpenImage();
    return;
}


void MainWindow::on_actionShow_Current_Image_triggered() {

    int dummy;

    if (currentImageWindow != nullptr) {
        currentImageWindow->GetDisplayBngd(&dummy);
        currentImageWindow->show();
    } else {
        StatusPrint("*** Warning - Can't show current image window, don't have current image.");
    }
}


void MainWindow::StatusPrint(const char *text) {

    ui->StatusLogTextEdit->selectAll();
    ui->StatusLogTextEdit->appendPlainText(text);
    ui->StatusLogTextEdit->moveCursor(QTextCursor::End);
    ui->StatusLogTextEdit->update();
}


void MainWindow::SetCCDTempText(const char *text) {

    ui->CCDTempLabel->setText(text);
}


void MainWindow::SetCCDStatusText(const char *text) {

    ui->CCDStatusLabel->setText(text);
}


void MainWindow::SetCCDCoolerPowerText(const char *text) {

    ui->CCDCoolingLabel->setText(text);
}



void MainWindow::on_actionTemp_Reg_On_Imaging_triggered() {

    double ccd_temp;
    bool Success;

    if (queryRDialog == nullptr) {
        queryRDialog = new QueryRDialog();
    }
    ccd_temp = 0.0;
    Success = queryRDialog->QueryR("Please enter desireed ccd temp", &ccd_temp, " degs F", -50.0, 30.0);
    if (! Success) return;

    if (! doSetTempOnCamera(&ImagingCCD, ccd_temp))
        StatusPrint("*** Warning - Can't set imaging ccd temperature.");

    return;
}


void MainWindow::SetCurrentSeriesStatusLabel(const char *text) {

    ui->SeriesStatusLabel->setText(text);
}


void MainWindow::SetExposureNumberLabel(const char *text) {

    ui->ExposureNumberLabel->setText(text);
}


void MainWindow::SetSequenceNumberLabel(const char *text) {

    ui->SequenceNumberLabel->setText(text);
}


void MainWindow::SetSeriesFileNameLabel(const char *text) {

    ui->SeriesFileNameLabel->setText(text);
}


void MainWindow::SetTimeToSeriesEndLabel(const char *text) {

    ui->TimeToSeriesEndlabel->setText(text);
}


void MainWindow::SetTimeToNextExposureLabel(const char *text) {

    ui->TimeToNextExpLabel->setText(text);
}


void MainWindow::SetCCDFilterLabel(const char *text) {

    ui->CCDFilterLabel->setText(text);
}


void MainWindow::SetUTLabel(const char *text) {

    ui->UTLabel->setText(text);
}


void MainWindow::SetLSTLabel(const char *text) {

    ui->LSTLabel->setText(text);
}

void MainWindow::GetLSTLabel(char *text, int len) {

    QString string = ui->LSTLabel->text();

    QByteArray ba = string.toLocal8Bit();
    strncpy(text, ba.data(), len);
}


void MainWindow::SetMJDLabel(const char *text) {

    ui->MJDLabel->setText(text);
}


void MainWindow::SetLocalLabel(const char *text) {

    ui->LocalTimeLabel->setText(text);
}


void MainWindow::SetCurrentImageExposeLabel(const char *text) {

    ui->ExposureLabel->setText(text);
}


void MainWindow::SetCurrentImageWhichCCDLabel(const char *text) {

    ui->WhichCCDLabel->setText(text);
}


void MainWindow::SetCurrentImageBinningLabel(const char *text) {

    ui->BinningLabel->setText(text);
}


void MainWindow::SetCurrentImageFrameSizeLabel(const char *text) {

    ui->FrameLabel->setText(text);
}


void MainWindow::SetCurrentImageFileNameLabel(const char *text) {

    ui->FileNameLabel->setText(text);
}


void MainWindow::SetCurrentImageObjectNameLabel(const char *text) {

    ui->ObjectNameLabel->setText(text);
}


void MainWindow::SetCurrentImageDirectoryLabel(const char *text) {

    ui->ObjectDirLabel->setText(text);
}

void MainWindow::updateStatusInfo() {

    bool enabled;
    char Message[80], buffer[80], *cptr;
    static int UpdateDomeScopeISFreq = 0;
    struct tm LocalTime, UTTime;
    time_t CurrentSeconds;
    double JDate;
    static double lst;
    double air_temp;
    int lsthrs, lstmin, lstsec;
    bool success;

    /* Don't update if exposure, download or getting ccd status in progress or already updating... */

    if (DontUpdate) return;

    DontUpdate = true;

    if (! DontUpdateCCD) {

        if (ccd->Linked) {

            /* Show current status of ccd */

            strncpy(buffer, "Linked: ", sizeof(buffer));
            if (ccd == &ImagingCCD) strncat(buffer, "I ", sizeof(buffer)-strlen(buffer)-1);
            if (ccd == &SpectroCCD) strncat(buffer, "S ", sizeof(buffer)-strlen(buffer)-1);
            if (ccd == &TrackingCCD) strncat(buffer, "T ", sizeof(buffer)-strlen(buffer)-1);
            SetCCDStatusText(buffer);
            success = QueryCCDTemperatureStatus(ccd, &enabled, &ccd->Temp, &air_temp, &ccd->TempSetPoint, &ccd->CoolerPower);
            ccd->TempOn = enabled;
            if (success) {
                if (ccd->TempOn) {
                    if (air_temp > -100.0) {
                        sprintf(buffer, "%5.1lf set: %5.1lf air: %5.1lf", ccd->Temp,
                            ccd->TempSetPoint, air_temp);
                    } else {
                        sprintf(buffer, "%5.1lf set: %5.1lf", ccd->Temp,
                            ccd->TempSetPoint);
                    }
                    SetCCDTempText(buffer);
                    if (ccd->CoolerPower > -100.0) {
                        sprintf(buffer, "On: %4.0lf%%", ccd->CoolerPower);
                    } else {
                        sprintf(buffer, "On");
                    }
                    SetCCDCoolerPowerText(buffer);
                } else {
                    if (air_temp > -100.0) {
                        sprintf(buffer, "%5.1lf air:%5.1lf", ccd->Temp, air_temp);
                    } else {
                        sprintf(buffer, "%5.1lf", ccd->Temp);
                    }
                    SetCCDTempText(buffer);
                    if (ccd->CoolerPower > -100.0) {
                        sprintf(buffer, "Off: %4.0lf%%", ccd->CoolerPower);
                    } else {
                        sprintf(buffer, "Off");
                    }
                    SetCCDCoolerPowerText(buffer);
                }
            } else {
                StatusPrint("*** WARNING - Can't get ccd temperature status...\n");
                SetCCDCoolerPowerText("Unknown");
            }
        } else {   /* Not Linked */

            SetCCDStatusText("Unlinked");
            SetCCDTempText("Unknown");
            SetCCDCoolerPowerText("Unknown");
        }

        if (ccd->filterPosition <= 0) {
            SetCCDFilterLabel("Unknown");
        } else {
            sprintf(Message, "%c", filterSet[ccd->filterPosition-1]);
            SetCCDFilterLabel(Message);
        }
    }

    // Update time displays

    if (! DontUpdateTime) {

        // UT

        time(&CurrentSeconds);
        UTTime = *gmtime(&CurrentSeconds);
        strftime(buffer, sizeof(buffer), "%X", &UTTime);
        SetUTLabel(buffer);

        // Local

        LocalTime = *localtime(&CurrentSeconds);
        strftime(buffer, sizeof(buffer), "%X", &LocalTime);
        SetLocalLabel(buffer);

       // Julian Date

        JulianDay(UTTime.tm_year+1900, UTTime.tm_mon,
                  UTTime.tm_mday, UTTime.tm_hour,
                  UTTime.tm_min, UTTime.tm_sec, 0,&JDate);
        sprintf(buffer, "%13.5lf", JDate-2400000.5);
        SetMJDLabel(buffer);

       // Local Sidereal Time

        lmst(JDate,&lst);
        lsthrs = int(floor(lst));
        lstmin = int(floor((lst-lsthrs)*60.0));
        lstsec = int(floor((lst-lsthrs-lstmin/60.0)*3600.0));
        sprintf(buffer, "%02i:%02i:%02i", lsthrs, lstmin, lstsec);
        SetLSTLabel(buffer);
    }

    /* If Image active, show its status */

    if (ccd->Image.light_frame.active) {
        sprintf(Message, "%6.2f", ccd->Image.light_frame.exposure);
        SetCurrentImageExposeLabel(Message);
        if (ccd->Image.light_frame.whichCCD == 0) {
            SetCurrentImageWhichCCDLabel("Imaging");
        } else {
            SetCurrentImageWhichCCDLabel("Tracking");
        }
        if (ccd->Image.light_frame.binning == 0) {
            SetCurrentImageBinningLabel("1x1");
        } else if (singleSettings.binning == 1) {
            SetCurrentImageBinningLabel("2x2");
        } else {
            SetCurrentImageBinningLabel("3x3");
        }
        sprintf(Message, "%d, %d, %d, %d", ccd->Image.light_frame.x, ccd->Image.light_frame.y,
            ccd->Image.light_frame.w, ccd->Image.light_frame.h);
        SetCurrentImageFrameSizeLabel(Message);
        if (strlen(ccd->Image.FileName) > 0) {
            cptr = strrchr(ccd->Image.FileName,'/') + 1;
            if (cptr == nullptr) {
                SetCurrentImageFileNameLabel(ccd->Image.FileName);
            } else {
                SetCurrentImageFileNameLabel(cptr);
            }
        }
        SetCurrentImageObjectNameLabel(ccd->Image.ObjectName);
    } else {
        sprintf(Message, "%6.2f", singleSettings.exposureTime);
        SetCurrentImageExposeLabel(Message);
        if (singleSettings.whichCCD == 0) {
            SetCurrentImageWhichCCDLabel("Imaging");
        } else {
            SetCurrentImageWhichCCDLabel("Tracking");
        }
        if (singleSettings.binning == 0) {
            SetCurrentImageBinningLabel("1x1");
        } else if (singleSettings.binning == 1) {
            SetCurrentImageBinningLabel("2x2");
        } else {
            SetCurrentImageBinningLabel("3x3");
        }
        sprintf(Message,"%d, %d, %d, %d", singleSettings.x, singleSettings.y,
            singleSettings.h, singleSettings.w);
        SetCurrentImageFrameSizeLabel(Message);
        SetCurrentImageObjectNameLabel(singleSettings.ObjectName);
        SetCurrentImageDirectoryLabel(singleSettings.ImageDir);
    }

    if (SeriesStarted) {
        if (PauseSeries) {
            SetCurrentSeriesStatusLabel("Paused");
        } else {
            SetCurrentSeriesStatusLabel("Running");
        }
    } else {
        SetCurrentSeriesStatusLabel("Not Active");
    }

    // Update dome status

    if ((! DontUpdateDome) && indiClient->isDomeConnected(INDI_DOME_NAME)) {
        if (UpdateDomeScopeISFreq > 2) {
            success = indiClient->getDomeStatus(INDI_DOME_NAME, &Observatory);
            if (success) {
                if (Observatory.DomeLinked) {
                    SetDomeLinkedLabel("Linked");
                    ui->DomeLinkCheckBox->setCheckState(Qt::Checked);
                } else {
                    SetDomeLinkedLabel("Unlinked");
                    ui->DomeLinkCheckBox->setCheckState(Qt::Unchecked);
                }
                sprintf(Message, "%i", int(Observatory.DomeCurrentAzimuth));
                SetDomeAzimuthLabel(Message);
                int domeSlit= Observatory.ShutterPercentOpen;
                if (domeSlit >= 100)
                    SetDomeShutterLabel("Fully Open");
                else if (domeSlit == 0)
                    SetDomeShutterLabel("Fully Closed");
                else if (domeSlit < 0)
                    SetDomeShutterLabel("Partial Open");
                else {
                    sprintf(Message, "%3d%% Open\n", domeSlit);
                    SetDomeShutterLabel(Message);
                }
                SetDomeConnectLabel("Connected");
                if (Observatory.Parked) {
                    SetDomeParkedLabel("Parked");
                } else {
                    SetDomeParkedLabel("Unparked");
                }
            } else {
                StatusPrint("*** Warning - Can't get Dome info. (updateStatusInfo)\n");
                SetDomeConnectLabel("Disconnected");
                SetDomeLinkedLabel("Unknown");
                SetDomeAzimuthLabel("Unknown");
                SetDomeShutterLabel("Unknown");
            }
        }
    } else {
        SetDomeConnectLabel("Disconnected");
        SetDomeLinkedLabel("Unknown");
        SetDomeAzimuthLabel("Unknown");
        SetDomeShutterLabel("Unknown");
    }

    // Update focuser status

    if (! DontUpdateFocuser) {
        if (doFocuserIsConnected()) {
            if (! doFocuserGetPosition(&FocuserSettings.currentPosition)) {
                StatusPrint("*** Warning - Can't get current focuser position (UpdateStatusInfo).");
            } else {
                sprintf(buffer, "%d", FocuserSettings.currentPosition);
                SetFocusPosLabel(buffer);
                if (! doFocuserGetTemperature(&FocuserSettings.Temperature)) {
                    StatusPrint("*** Warning - Can't get current focuser temperature (UpdateStatusInfo).");
                } else {
                    sprintf(buffer, "%5.1lf C", FocuserSettings.Temperature);
                    SetFocusTempLabel(buffer);
                    SetFocusSerialLabel("Open");
                }
            }
        } else {
            SetFocusPosLabel("Unknown");
            SetFocusTempLabel("Unknown");
            SetFocusSerialLabel("Closed");
        }
    } else {
        SetFocusPosLabel("Unknown");
        SetFocusTempLabel("Unknown");
        SetFocusSerialLabel("Closed");
    }

    // Update mount status

    if (! DontUpdateMount) {
        if (UpdateDomeScopeISFreq > 2) {
            if (mount.IsConnected()) {
                double RA, DEC, secs, az, alt;
                int hours, mins, degs;
                if (! mount.getRADEC(&RA, &DEC)) {
                    SetRALabel("Unknown");
                    SetDECLabel("Unknown");
                    SetScopeStatusLabel("Unknown");
                } else {
                    ConvertRAtoHMS(RA, &hours, &mins, &secs);
                    sprintf(buffer, "%02d:%02d:%02d", hours, mins, int(secs));
                    SetRALabel(buffer);
                    ConvertDECtoDMS(DEC, &degs, &mins, &secs);
                    if (DEC >= 0.0)
                        sprintf(buffer, " %02d:%02d:%02d", degs, mins, int(secs));
                    else
                        sprintf(buffer, "-%02d:%02d:%02d", degs, mins, int(secs));

                    SetDECLabel(buffer);
                    astroCalcs.EquatorialToHorizontal(lst-RA, DEC, &az, &alt);
                    sprintf(buffer, "%6.1lf", az);
                    SetAziLabel(buffer);
                    sprintf(buffer, "%6.1lf", alt);
                    SetAltLabel(buffer);
                    double HA = lst - RA;
                    if (HA > 12.0) HA -= 24.0;
                    if (HA < -12.0) HA += 24.0;
                    sprintf(buffer, "%7.4f", HA);
                    SetHALabel(buffer);
                    if (mount.IsMountSlewing()) {
                        SetScopeStatusLabel("Slewing");
                    } else {
                        SetScopeStatusLabel("Tracking");
                    }
                }
            } else {
                SetRALabel("Unknown");
                SetDECLabel("Unknown");
                SetScopeStatusLabel("Unknown");
            }
        }
    }

    // Update stuff from instrument controller

    if (! DontUpdateInstrumentController) {
        if (UpdateDomeScopeISFreq > 2) {

            int port;
            char mcStatus[20];

            // Check if instrument controller is connected

            if (instrumentController->Grab()) {

                //  Get spectrograph status


                // Get mirror cover status

                if (instrumentController->MCGetStatus(mcStatus, sizeof(mcStatus))) {
                    if (strcmp(mcStatus, INSTRUMENT_CONTROLLER_COVERS_STATUS_OPEN) == 0) {
                        ui->ScopeCoversLabel->setText("Open");
                    } else if (strcmp(mcStatus, INSTRUMENT_CONTROLLER_COVERS_STATUS_CLOSED) == 0) {
                        ui->ScopeCoversLabel->setText("Closed");
                    } else {
                        ui->ScopeCoversLabel->setText("Unknown");
                    }
                } else {
                    ui->ScopeCoversLabel->setText("Unknown");
                }

                // Get instrument selector status

                if (instrumentController->ISGetPort(&port)) {
                    SetInstrumentSelectorPortButtons(port);
                } else {
                    SetInstrumentSelectorPortButtons(0); // None checked, don't know
                }

                // Get AC Outlet status

                int acState;
                if (instrumentController->ACGetState(&acState)) {
                    if (acState & 0x01) ui->PowerUp1CheckBox->setChecked(true);
                    else ui->PowerUp1CheckBox->setChecked(false);
                    if (acState & 0x02) ui->PowerUp2CheckBox->setChecked(true);
                    else ui->PowerUp2CheckBox->setChecked(false);
                    if (acState & 0x04) ui->PowerUp3CheckBox->setChecked(true);
                    else ui->PowerUp3CheckBox->setChecked(false);
                    if (acState & 0x08) ui->PowerUp4CheckBox->setChecked(true);
                    else ui->PowerUp4CheckBox->setChecked(false);
                    if (acState & 0x10) ui->PowerUp5CheckBox->setChecked(true);
                    else ui->PowerUp5CheckBox->setChecked(false);
                    if (acState & 0x20) ui->PowerUp6CheckBox->setChecked(true);
                    else ui->PowerUp6CheckBox->setChecked(false);
                }
                instrumentController->Release();
            } else {
                SetSpectrographSourceLabel("Unknown");
                SetSpectrographWavelengthLabel("Unknown");
                ui->ScopeCoversLabel->setText("Unknown");
                SetInstrumentSelectorPortButtons(0); // none are set
            }
        }
    }

    if (UpdateDomeScopeISFreq > 5)
        UpdateDomeScopeISFreq = 0;
    else
        UpdateDomeScopeISFreq++;

    ui->StatusLogTextEdit->update();

    DontUpdate = false;
    return;
}


void MainWindow::on_actionEstablish_Link_Imaging_triggered() {

    int i, Linked, status;
    char Message[300];

    if (ImagingCCD.Linked) {
        StatusPrint("*** INFO - Already Linked to imaging ccd\n");
        return;
    } else if (SpectroCCD.Linked) {
        StatusPrint("*** WARNING - Already Linked to Spectro CCD, can only "
            "handle one CCD at a time...\n");
        return;
    }

    /* Link to camera, try at most 4 times */

    ccd = &ImagingCCD;
    strncpy(ccd->name, ccdSettings.ImagingType, sizeof(ccd->name));
    strncpy(ccd->port, ccdSettings.ImagingPort, sizeof(ccd->port));
    ccd->make = ccdSettings.ImagingMake;

    Linked = false;
    ccd->Linked = false;
    for (i=0; i<4; i++) {
        Linked = establish_link(ccd, true);
        if (Linked)
            break;
        usleep(100000);
    }
    if (! Linked) {
        sprintf(Message, "*** WARNING - Can't open imaging camera %s, giving up.\n", ccd->name);
        StatusPrint(Message);
        return;
    }

    ccd->Linked = true;

    /* Get CCD info */

    singleSettings.binning = seriesSettings.binning = biasFrameSettings.binning =
            darkFrameSettings.binning = flatFrameSettings.binning = stackSettings.binning = 1;
    ccd->Linked = get_ccd_info(ccd);
    GetCCDFrameSettings(ccd,&singleSettings.x,&singleSettings.y,
                         &singleSettings.w,&singleSettings.h,
                         singleSettings.binning);
    GetCCDFrameSettings(ccd,&seriesSettings.x,&seriesSettings.y,
                         &seriesSettings.w,&seriesSettings.h,
                         seriesSettings.binning);
    GetCCDFrameSettings(ccd,&biasFrameSettings.x,&biasFrameSettings.y,
                         &biasFrameSettings.w,&biasFrameSettings.h,
                         biasFrameSettings.binning);
    GetCCDFrameSettings(ccd,&darkFrameSettings.x,&darkFrameSettings.y,
                         &darkFrameSettings.w,&darkFrameSettings.h,
                         darkFrameSettings.binning);
    GetCCDFrameSettings(ccd,&flatFrameSettings.x,&flatFrameSettings.y,
                         &flatFrameSettings.w,&flatFrameSettings.h,
                         flatFrameSettings.binning);
    GetCCDFrameSettings(ccd,&stackSettings.x,&stackSettings.y,
                         &stackSettings.w,&stackSettings.h,
                         stackSettings.binning);

    // Allocate memory for frames

    long numBytes = ccd->info.readoutInfo[0].width*ccd->info.readoutInfo[0].height*sizeof(ushort);
    if (ccd->Image.bias_frame.frame == nullptr)
        ccd->Image.bias_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->Image.dark_frame.frame == nullptr)
        ccd->Image.dark_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->Image.light_frame.frame == nullptr)
        ccd->Image.light_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.light_frame.frame == nullptr)
        ccd->FlatImage.light_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.bias_frame.frame == nullptr)
        ccd->FlatImage.bias_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.dark_frame.frame == nullptr)
        ccd->FlatImage.dark_frame.frame = (ushort *) malloc(numBytes);

    /* Also show current status */

    doShowStatus(ccd, &status);
}


void MainWindow::on_actionClose_Link_Imaging_triggered() {

    establish_link(&ImagingCCD, false);
}


void MainWindow::on_actionTemp_Reg_Off_Imaging_triggered() {

    doSetTempOffCamera(&ImagingCCD);
}


void MainWindow::on_actionExpose_Single_Frame_triggered() {

    /* Save current settings in case "cancel" button hit */

    memcpy(&singleSettings_Save,&singleSettings, sizeof(singleSettings));

    /* Create the dialog if not already done */

    if (singleSettingsDialog == nullptr)
        singleSettingsDialog = new SingleSettingsDialog();

    /* Update the dialog values */

    singleSettingsDialog->SetSingleSettings();

   /* show the dialog */

   singleSettingsDialog->ShowTheDialog();

    return;

}


void MainWindow::on_actionCameras_triggered() {

    if (cameraSettingsDialog == nullptr)
        cameraSettingsDialog = new CameraSettingsDialog();

    cameraSettingsDialog->ShowTheDialog();
}


void MainWindow::on_actionExpose_Bias_Frames_triggered() {

    if (biasFrameSettingsDialog == nullptr)
        biasFrameSettingsDialog = new BiasFrameSettingsDialog();

    if (biasFrameSettings.exposureTime < 0.0)
        biasFrameSettings.exposureTime = ccd->MinExposure;

    biasFrameSettingsDialog->ShowTheDialog(ccd, &biasFrameSettings);
}


void MainWindow::on_actionExpose_Dark_Frames_triggered() {

    if (darkFrameSettingsDialog == nullptr)
        darkFrameSettingsDialog = new DarkFrameSettingsDialog();

    darkFrameSettingsDialog->ShowTheDialog(ccd, &darkFrameSettings);
}


void MainWindow::on_actionExpose_Flat_Frames_triggered() {

    if (flatFrameDialog == nullptr)
        flatFrameDialog = new FlatFrameDialog();

    flatFrameDialog->ShowTheDialog(&flatFrameSettings);
}


void MainWindow::on_actionB_blue_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to B filter.");
    int position = BFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionV_green_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to v filter.");
    int position = VFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionR_red_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to R filter.");
    int position = RFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionI_Infrared_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to I filter.");
    int position = IFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionH_H_alpha_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to H filter.");
    int position = HFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionG_Grating_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to G filter.");
    int position = GFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionC_Clear_or_Empty_triggered() {

    int status;

    StatusPrint("*** Info - Setting filter wheel to C filter.");
    int position = CFILTERNUM+1;
    doFilterWheel(ccd, FW_FUNCTION_MOVE, &status, &position);
}


void MainWindow::on_actionExpose_Series_Frames_triggered() {

    if (seriesSettingsDialog == nullptr)
        seriesSettingsDialog = new SeriesSettingsDialog();

    seriesSettingsDialog->ShowTheDialog(ccd, &seriesSettings);
}


void MainWindow::on_SeriesPauseResumePushButton_clicked() {

    PauseSeries = ! PauseSeries;
}


void MainWindow::on_SeriesStopButton_clicked() {

    StopSeries = true;
}


void MainWindow::on_actionOpen_Calibrate_triggered() {

    OpenAndCalibrateImage();
}


void MainWindow::on_actionView_Edit_Object_List_triggered() {

    ShowObjectListDialog();
}


void MainWindow::on_actionSave_triggered() {

    SaveImage(false);
}


void MainWindow::SaveImage(bool as) {

    FILE *fptr;
    char *FileName, Message[500], Prompt[160], dir[MAX_DIR_CHARS];
    QString fileName;
    QByteArray ba;

    if (! ccd->Image.light_frame.active) {
        StatusPrint("*** Warning - No currently active frame to save...");
        return;
    }
    if (as) { // Do a save-as save

        // Prompt for file name

        QFileDialog dialog(this, "Save File");
        strncpy(dir, lastDirUsed, sizeof(dir));
        if (strlen(singleSettings.ImageDir) > 0)
            strncpy(dir, singleSettings.ImageDir, sizeof(dir));

        do {
            fileName = QFileDialog::getSaveFileName(this, "Save File", dir, "Images (*.fits)");
            ba = fileName.toLocal8Bit();
            FileName = ba.data();

            if (fileName == nullptr)
                return;
           fptr = fopen(FileName, "rb");

           // If file doesn't exist, just save and return

           if (fptr == nullptr) {
               writeFITS(&ccd->Image, LIGHT_INDEX, FileName, ccd->Image.ObjectName);
               sprintf(Message, "*** Info - Image file %s saved\n", FileName);
               StatusPrint(Message);
               return;
           }

           // If file does exist ask if user wants to overwrite

           fclose(fptr);
           sprintf(Prompt, "File %s exists, overwrite it?", FileName);
           int ret = MessageBox(Prompt, YESNO, false);
           switch (ret) {
               case CANCEL:  // do nothing & return
                   return;
               case YES: // overwrite file & return
                   remove(FileName);
                   writeFITS(&ccd->Image, LIGHT_INDEX, FileName, ccd->Image.ObjectName);
                   sprintf(Message, "*** Info - Saving image file %s\n", FileName);
                   StatusPrint(Message);
                   return;
               case NO: // display save file dialog again
                   break;
           }
        } while (true);

    } else {  // Do just a save

        // If saved already, just overwrite

        if (strlen(ccd->Image.FileName) != 0) {
            remove(ccd->Image.FileName);
            writeFITS(&ccd->Image, LIGHT_INDEX, ccd->Image.FileName, ccd->Image.ObjectName);
            sprintf(Message, "*** Info - Image file %s saved\n", ccd->Image.FileName);
            StatusPrint(Message);
            return;
        }

        // If not saved already, prompt for file name

        QFileDialog dialog(this, "Save File");
        strncpy(dir, DEFAULT_IMAGE_DIRECTORY, sizeof(dir));
        if (strlen(singleSettings.ImageDir) > 0)
            strncpy(dir, singleSettings.ImageDir, sizeof(dir));

        do {
            fileName = QFileDialog::getSaveFileName(this, "Save File", dir, "Images (*.fits)");
            ba = fileName.toLocal8Bit();
            FileName = ba.data();

            if (fileName == nullptr)
                return;

           fptr = fopen(FileName, "rb");

            // If file doesn't exist, just save and return

            if (fptr == nullptr) {
                writeFITS(&ccd->Image, LIGHT_INDEX, FileName, ccd->Image.ObjectName);
                sprintf(Message, "*** Info - Image file %s saved\n", FileName);
                StatusPrint(Message);
                return;
            }

            // If file does exist ask if user wants to overwrite

            fclose(fptr);
            sprintf(Prompt, "File %s exists, overwrite it?", FileName);
            int ret = MessageBox(Prompt, YESNO, false);
            switch (ret) {
                case CANCEL:  // do nothing & return
                    return;
                case YES: // overwrite file & return
                    remove(FileName);
                    writeFITS(&ccd->Image, LIGHT_INDEX, FileName, ccd->Image.ObjectName);
                    sprintf(Message, "*** Info - Saving image file %s\n", FileName);
                    StatusPrint(Message);
                    return;
                case NO: // display save file dialog again
                    break;
            }
        } while (true);
    }
}


void MainWindow::on_actionSave_As_triggered() {

    SaveImage(true);
}


void MainWindow::on_actionObservatory_triggered() {

    if (observatorySettingsDialog == nullptr)
        observatorySettingsDialog = new ObservatorySettingsDialog;

    observatorySettingsDialog->ShowThisDialog(&ObsSettings);
}


void MainWindow::SetInstrumentSelectorPortButtons(int port) {

    SettingISCheckBoxBySoftware = true;
    switch (port) {
        case 1:
            ui->ISPort1RadioButton->setChecked(true);
            break;
        case 2:
            ui->ISPort2RadioButton->setChecked(true);
            break;
        case 3:
            ui->ISPort3RadioButton->setChecked(true);
            break;
        case 4:
            ui->ISPort4RadioButton->setChecked(true);
            break;
        default:
            ui->ISPort1RadioButton->setAutoExclusive(false);
            ui->ISPort1RadioButton->setChecked(false);
            ui->ISPort1RadioButton->setAutoExclusive(true);
            ui->ISPort2RadioButton->setAutoExclusive(false);
            ui->ISPort2RadioButton->setChecked(false);
            ui->ISPort2RadioButton->setAutoExclusive(true);
            ui->ISPort3RadioButton->setAutoExclusive(false);
            ui->ISPort3RadioButton->setChecked(false);
            ui->ISPort3RadioButton->setAutoExclusive(true);
            ui->ISPort4RadioButton->setAutoExclusive(false);
            ui->ISPort4RadioButton->setChecked(false);
            ui->ISPort4RadioButton->setAutoExclusive(true);
    }
    DoMainEvents();
    SettingISCheckBoxBySoftware = false;
}


void MainWindow::on_OpenObsPushButton_clicked()
{

}


void MainWindow::on_CloseObsPushButton_clicked()
{

}


void MainWindow::on_DomeAllStopPushButton_clicked()
{

}


void MainWindow::on_ScopeSlewNButton_clicked()
{

}


void MainWindow::on_ScopeSlewSButton_clicked()
{

}


void MainWindow::on_ScopeSlewEButton_clicked()
{

}


void MainWindow::on_ScopeSlewWButton_clicked() {

}


void MainWindow::on_DomeGoButton_clicked() {

    char Message[300];
    double azimuth = double(ui->DomeGotoSpinBox->value());

    // Check if connected to dome

    if (! indiClient->isDomeConnected(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Can't move dome. Dome %s NOT connected.", INDI_DOME_NAME);
        StatusPrint(Message);
    }

    // If dome linked to scope, don't allow "manual" movement

    if (indiClient->isDomeSlaved(INDI_DOME_NAME)) {
        StatusPrint("*** Info - can't manually move dome if linked to scope.  Unlink it first. (on_DomeGoButton_clicked)");
        return;
    }

    if (! indiClient->MoveDomeAbsolute(INDI_DOME_NAME, azimuth)) {
        sprintf(Message, "*** Warning - Error trying to move dome %s to %lf", INDI_DOME_NAME, azimuth);
        StatusPrint(Message);
    }
}


void MainWindow::on_DomeLinkCheckBox_stateChanged(int state) {

    indiClient->SlaveDomeToScope(INDI_DOME_NAME, (state == Qt::CheckState::Checked));
}


void MainWindow::SetDomeAzimuthLabel(const char *text) {

    ui->DomeAzimuthLabel->setText(text);
}


void MainWindow::SetRALabel(const char *text) {

    ui->ScopeRALabel->setText(text);
}


void MainWindow::SetDECLabel(const char *text) {

    ui->ScopeDECLabel->setText(text);
}


void MainWindow::SetAziLabel(const char *text) {

    ui->ScopeAzimuthLabel->setText(text);
}


void MainWindow::SetAltLabel(const char *text) {

    ui->ScopeAltitudeLabel->setText(text);
}


void MainWindow::SetHALabel(const char *text) {

    ui->ScopeHALabel->setText(text);
}


void MainWindow::SetFocusPosLabel(const char *text) {

    ui->FocusPosLabel->setText(text);
}


void MainWindow::SetFocusTempLabel(const char *text) {

    ui->FocusTempLabel->setText(text);
}


void MainWindow::SetFocusSerialLabel(const char *text) {

    ui->FocusSerialLabel->setText(text);
}


void MainWindow::on_actionOpen_Mirror_Covers_triggered() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    StatusPrint("*** Info - Opening mirror covers...");
    ui->ScopeCoversLabel->setText("Opening");
    if (!instrumentController->MCOpen()) {
        StatusPrint("*** Warning - Failed to open mirror covers.");
        ui->ScopeCoversLabel->setText("Closed");
    } else {
        StatusPrint("*** Info - Mirror covers should be open.");
        ui->ScopeCoversLabel->setText("Open");
    }
    instrumentController->Release();

    StatusPrint("*** Info - Mirror covers should be open...");
}


void MainWindow::on_actionClose_Mirror_Covers_triggered() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    StatusPrint("*** Info - Closing mirror covers...");
    ui->ScopeCoversLabel->setText("Closing");
    if (!instrumentController->MCClose()) {
        StatusPrint("*** Warning - Failed to close mirror covers.");
        ui->ScopeCoversLabel->setText("Open");
    } else {
        StatusPrint("*** Info - Mirror covers should be closed.");
        ui->ScopeCoversLabel->setText("Closed");
    }
    instrumentController->Release();

    StatusPrint("*** Info - Closing mirror covers...");
}


void MainWindow::on_actionPark_Scope_triggered() {

    if (! mount.Park()) {
        StatusPrint("*** Warning - Couldn't park mount");
    } else {
        StatusPrint("*** Info - Mount should be parked.");
    }
}


void MainWindow::on_actionLink_To_Scope_triggered() {

    if (! mount.Connect()) {
        StatusPrint("*** Warning - Can't connect to mount");
        return;
    }
}


void MainWindow::on_actionUnlink_From_Scope_triggered() {

    mount.Disconnect();
    StatusPrint("*** Info - Disconnected from mount");
}


void MainWindow::on_actionInitialize_Scope_triggered()
{

}


void MainWindow::on_actionInitialize_FW_triggered()
{

}


void MainWindow::on_actionShow_Photometry_Plot_triggered() {

    if (photometryPlotWindow == nullptr)
        photometryPlotWindow = new PhotometryPlotWindow();
    photometryPlotWindow->ShowTheWindow();
}


void MainWindow::on_actionOpen_Shutter_triggered() {

    char Message[300];

    // Check if dome connected

    if (! indiClient->isDomeConnected(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Can't close dome %s shutter. It's NOT connected", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }

    // Check if dome is home (must be to open shutter)

    if (! indiClient->isDomeHome(INDI_DOME_NAME)) {
        StatusPrint("*** Warning - Can't open shutter. Dome not at home (on_actionOpen_Shutter_triggered).");
        return;
    }

    // Dome home, so open shutter

    usleep(1000000);
    if (! indiClient->openDomeShutter(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Error opening dome %s shutter.", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }
    sprintf(Message, "*** Info - Dome %s shutter should be open", INDI_DOME_NAME);
    StatusPrint(Message);
}


void MainWindow::on_actionClose_Shutter_triggered() {

    char Message[300];

    // Check if dome connected

    if (! indiClient->isDomeConnected(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Can't close dome %s shutter. It's NOT connected", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }

    // Check if dome is home (must be to close shutter)

    if (! indiClient->isDomeHome(INDI_DOME_NAME)) {
        StatusPrint("*** Warning - Can't close shutter. Dome not at home (on_actionClose_Shutter_triggered).");
        return;
    }

    // Dome home, so close shutter

    usleep(1000000);
    if (! indiClient->closeDomeShutter(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Error closing dome %s shutter.", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }
    sprintf(Message, "*** Info - Dome %s shutter should be closed", INDI_DOME_NAME);
    StatusPrint(Message);
}


void MainWindow::on_actionSend_Dome_Home_triggered() {

    char Message[300];

    // Check if dome connected

    if (! indiClient->isDomeConnected(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Can't home dome %s shutter. It's NOT connected", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }

    if (! indiClient->sendDomeHome(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Error homing dome %s.", INDI_DOME_NAME);
        StatusPrint(Message);
        return;
    }
}


void MainWindow::SetDomeLinkedLabel(const char *text) {

    ui->DomeLinkedlLabel->setText(text);
}


void MainWindow::SetDomeShutterLabel(const char *text) {

    ui->DomeShutterLabel->setText(text);
}


void MainWindow::SetDomeConnectLabel(const char *text) {

    ui->DomeConnectLabel->setText(text);
}

void MainWindow::SetDomeParkedLabel(const char *text) {

    ui->DomeParkedlLabel->setText(text);
}


void MainWindow::on_actionSlew_Scope_triggered() {

    OBJECT curObject;

    // Check if dialog exists & create if not

    if (slewScopeDialog == nullptr) {
        slewScopeDialog = new SlewScopeDialog();
    }

    memset(&curObject, 0, sizeof(curObject));
    GetObjectInfo(singleSettings.ObjectName, &curObject);
    slewScopeDialog->ShowTheDialog(&curObject);
}


void MainWindow::on_actionEstablish_Link_Spectro_triggered() {

    int i, Linked, status;
    char Message[300];

    if (SpectroCCD.Linked) {
        StatusPrint("*** INFO - Already Linked to Spectro ccd\n");
        return;
    } else if (ImagingCCD.Linked) {
        StatusPrint("*** WARNING - Already Linked to Imaging CCD, can only "
            "handle one CCD at a time...\n");
        return;
    }

    /* Link to camera, try at most 4 times */

    ccd = &SpectroCCD;
    strncpy(ccd->name, ccdSettings.SpectroType, sizeof(ccd->name));
    strncpy(ccd->port, ccdSettings.SpectroPort, sizeof(ccd->port));
    ccd->make = ccdSettings.SpectroMake;

    Linked = false;
    ccd->Linked = false;
    for (i=0; i<4; i++) {
        Linked = establish_link(ccd, true);
        if (Linked)
            break;
        usleep(100000);
    }
    if (! Linked) {
        sprintf(Message, "*** WARNING - Can't open spectro camera %s, giving up.\n", ccd->name);
        StatusPrint(Message);
        return;
    }

    ccd->Linked = true;

    /* Get CCD info */

    singleSettings.binning = seriesSettings.binning = biasFrameSettings.binning =
            darkFrameSettings.binning = flatFrameSettings.binning = stackSettings.binning = 1;
    ccd->Linked = get_ccd_info(ccd);
    GetCCDFrameSettings(ccd,&singleSettings.x,&singleSettings.y,
                         &singleSettings.w,&singleSettings.h,
                         singleSettings.binning);
    GetCCDFrameSettings(ccd,&seriesSettings.x,&seriesSettings.y,
                         &seriesSettings.w,&seriesSettings.h,
                         seriesSettings.binning);
    GetCCDFrameSettings(ccd,&biasFrameSettings.x,&biasFrameSettings.y,
                         &biasFrameSettings.w,&biasFrameSettings.h,
                         biasFrameSettings.binning);
    GetCCDFrameSettings(ccd,&darkFrameSettings.x,&darkFrameSettings.y,
                         &darkFrameSettings.w,&darkFrameSettings.h,
                         darkFrameSettings.binning);
    GetCCDFrameSettings(ccd,&flatFrameSettings.x,&flatFrameSettings.y,
                         &flatFrameSettings.w,&flatFrameSettings.h,
                         flatFrameSettings.binning);
    GetCCDFrameSettings(ccd,&spectraCalFrameSettings.x,&spectraCalFrameSettings.y,
                        &spectraCalFrameSettings.w,&spectraCalFrameSettings.h,
                        spectraCalFrameSettings.binning);
    GetCCDFrameSettings(ccd,&stackSettings.x,&stackSettings.y,
                         &stackSettings.w,&stackSettings.h,
                         stackSettings.binning);

    // Allocate memory for frames

    long numBytes = ccd->info.readoutInfo[0].width*ccd->info.readoutInfo[0].height*sizeof(ushort);
    if (ccd->Image.bias_frame.frame == nullptr)
        ccd->Image.bias_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->Image.dark_frame.frame == nullptr)
        ccd->Image.dark_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->Image.light_frame.frame == nullptr)
        ccd->Image.light_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.light_frame.frame == nullptr)
        ccd->FlatImage.light_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.bias_frame.frame == nullptr)
        ccd->FlatImage.bias_frame.frame = (ushort *) malloc(numBytes);
    if (ccd->FlatImage.dark_frame.frame == nullptr)
        ccd->FlatImage.dark_frame.frame = (ushort *) malloc(numBytes);

    /* Also show current status */

    doShowStatus(ccd, &status);
}


void MainWindow::on_actionClose_Link_Spectro_triggered() {

    establish_link(&SpectroCCD, false);
}


void MainWindow::on_actionTemp_Reg_On_Spectro_triggered() {

    double ccd_temp;
    bool Success;

    if (queryRDialog == nullptr) {
        queryRDialog = new QueryRDialog();
    }
    ccd_temp = 0.0;
    Success = queryRDialog->QueryR("Please enter desireed ccd temp", &ccd_temp, " degs F", -50.0, 30.0);
    if (! Success) return;

    if (! doSetTempOnCamera(&SpectroCCD, ccd_temp))
        StatusPrint("*** Warning - Can't set spectro ccd temperature.");

    return;
}


void MainWindow::on_actionTemp_Reg_Off_Spectro_triggered() {

    doSetTempOffCamera(&SpectroCCD);
}


void MainWindow::on_actionSet_Wavelength_triggered() {

    double wavelength;
    int iWavelength;
    bool Success, sourceOn;

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    if (queryRDialog == nullptr) {
        queryRDialog = new QueryRDialog();
    }

    if (! instrumentController->SPGetWavelengthSource(&iWavelength, &sourceOn)) {
        StatusPrint("*** Warning - Can't set spectrograph wavelength.");
        instrumentController->Release();
        return;
    }
    wavelength = iWavelength;
    Success = queryRDialog->QueryR("Please enter desireed wavelength", &wavelength, "(A)", 4000.0, 7000.0);
    if (! Success) {
        instrumentController->Release();
        return;
    }

    if (! instrumentController->SPSetWavelengthMicrometer(wavelength))
        StatusPrint("*** Warning - Can't set spectrograph wavelength.");

    instrumentController->Release();
}


void MainWindow::on_actionTurn_on_Source_triggered() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    if (! instrumentController->SPLampOn())
        StatusPrint("*** Warning - Can't turn on spectrograph source.");

    instrumentController->Release();
}


void MainWindow::on_actionTurn_Off_Source_triggered() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    if (! instrumentController->SPLampOff())
        StatusPrint("*** Warning - Can't turn off spectrograph source.");

    instrumentController->Release();
}


void MainWindow::SetSpectrographSourceLabel(const char *text) {

    ui->SpectrographSourceLabel->setText(text);
}


void MainWindow::SetSpectrographWavelengthLabel(const char *text) {

    ui->SpectrographWavelengthLabel->setText(text);
}


void MainWindow::on_actionSet_AC_Outlet_Usage_triggered() {

    if (editACOutletNamesDialog == nullptr) {
        editACOutletNamesDialog = new EditACOutletNamesDialog();
    }

    editACOutletNamesDialog->ShowTheDialog();
}


bool MainWindow::SetACOutletName(int outletNum, const char *name) {

    // Check if outlet is valid

    if ((outletNum < 1) || (outletNum > NUM_AC_OUTLETS)) return false;

    strncpy(ACOutletNames[outletNum-1], name, MAX_LENGTH_AC_OUTLET_NAME);
    switch(outletNum) {
        case 1: // Outlet #1
            ui->PowerUp1CheckBox->setText(name);
            break;
        case 2: // Outlet #2
            ui->PowerUp2CheckBox->setText(name);
            break;
        case 3: // Outlet #3
            ui->PowerUp3CheckBox->setText(name);
            break;
        case 4: // Outlet #4
            ui->PowerUp4CheckBox->setText(name);
            break;
        case 5: // Outlet #5
            ui->PowerUp5CheckBox->setText(name);
            break;
        case 6: // Outlet #6
            ui->PowerUp6CheckBox->setText(name);
            break;
    }

    return true;
}


char *MainWindow::GetACOutletName(int outletNum) {

    if ((outletNum < 1) || (outletNum > NUM_AC_OUTLETS)) return nullptr;

    return ACOutletNames[outletNum-1];
}


void MainWindow::on_PowerUp1CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp1CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(1);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(1));
    } else {
        instrumentController->ACTurnOff(1);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(1));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_PowerUp2CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp2CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(2);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(2));
    } else {
        instrumentController->ACTurnOff(2);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(2));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_PowerUp3CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp3CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(3);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(3));
    } else {
        instrumentController->ACTurnOff(3);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(3));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_PowerUp4CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp4CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(4);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(4));
    } else {
        instrumentController->ACTurnOff(4);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(4));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_PowerUp5CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp5CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(5);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(5));
    } else {
        instrumentController->ACTurnOff(5);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(5));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_PowerUp6CheckBox_clicked() {

    // Grab instrument controller if available

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        return;
    }

    bool checked = ui->PowerUp6CheckBox->isChecked();
    char Message[200];
    if (checked) {
        instrumentController->ACTurnOn(6);
        sprintf(Message, "*** Info - Turned on %s",  GetACOutletName(6));
    } else {
        instrumentController->ACTurnOff(6);
        sprintf(Message, "*** Info - Turned off %s",  GetACOutletName(6));
    }
    StatusPrint(Message);
    instrumentController->Release();
}


void MainWindow::on_actionConnect_triggered() {

    char Message[300];

    if (indiClient->ConnectToDome(INDI_DOME_NAME)) {
        sprintf(Message, "*** Info - Dome %s is connected.", INDI_DOME_NAME);
        StatusPrint(Message);
        DontUpdateDome = false;
    } else {
        sprintf(Message, "*** Warning - Dome %s is NOT connected.", INDI_DOME_NAME);
        StatusPrint(Message);
        DontUpdateDome = true;
    }
}



void MainWindow::on_actionDisconnect_triggered() {

    char Message[300];

    if (indiClient->isDomeConnected(INDI_DOME_NAME)) {
        indiClient->DisconnectFromDome(INDI_DOME_NAME);
        sprintf(Message, "*** Info - Should be disconnected from dome %s.", INDI_DOME_NAME);
        StatusPrint(Message);
        DontUpdateDome = true;
    } else {
        sprintf(Message, "*** Info - Dome %s not connected, so can't disconnect.", INDI_DOME_NAME);
        StatusPrint(Message);
    }
}



void MainWindow::on_actionSet_Instr_Sel_Port_Assigns_triggered() {

    if (editInstrumentSelectorPortsDialog == nullptr) {
        editInstrumentSelectorPortsDialog = new EditInstrumentSelectorPortsDialog();
    }

    editInstrumentSelectorPortsDialog->ShowTheDialog();

}


void MainWindow::on_actionReset_CCD_triggered() {

    sxpress->Reset();
}


bool MainWindow::SetISPortName(int portNum, const char *name) {

    // Check if port # is valid

    if ((portNum < 1) || (portNum > NUM_IS_PORTS)) return false;

    strncpy(ISPortNames[portNum-1], name, MAX_LENGTH_IS_PORT_NAME);
    switch(portNum) {
        case 1: // Port #1
            ui->ISPort1RadioButton->setText(name);
            break;
        case 2: // Port #2
            ui->ISPort2RadioButton->setText(name);
            break;
        case 3: // Port #3
            ui->ISPort3RadioButton->setText(name);
            break;
        case 4: // Port #4
            ui->ISPort4RadioButton->setText(name);
            break;
    }

    return true;
}


char *MainWindow::GetISPortName(int portNum) {

    if ((portNum < 1) || (portNum > NUM_IS_PORTS)) return nullptr;

    return ISPortNames[portNum-1];
}


void MainWindow::on_actionOn_Off_Ask_Save_Image_triggered() {

    DontAskSaveImage = ! DontAskSaveImage;
}


void MainWindow::on_actionOn_Off_Image_Progress_triggered() {

    DontShowImageProgress = ! DontShowImageProgress;
}


void MainWindow::on_actionOn_Off_Debug_Mode_triggered() {

    GlobalDebug = ! GlobalDebug;
}


void MainWindow::on_actionShow_Spectra_Image_triggered() {

    if (spectraImageWindow == nullptr) {
        spectraImageWindow = new SpectraImageWindow(DEFAULT_SXPRESS_H694_NCOLS, DEFAULT_SXPRESS_H694_NROWS);
    }
    if (spectraImageWindow != nullptr) {
        spectraImageWindow->show();
    } else {
        StatusPrint("*** Warning - Can't show spectra image window, don't have a spectra image.");
    }

}


void MainWindow::on_actionFocuserConnect_triggered() {

    char Message[300];

    if (! doFocuserConnect()) {
        StatusPrint("*** Warning - Can't connect to focuser...");
    } else {
        sprintf(Message, "*** Info - Connected to focuser: %s", INDI_FOCUSER_NAME);
        StatusPrint(Message);
    }
}


void MainWindow::on_actionFocuserDisconnect_triggered() {

    char Message[300];

    if (! doFocuserDisconnect()) {
        StatusPrint("*** Warning - Can't disconnect from focuser, it's not connected...");
    } else {
        sprintf(Message, "*** Info - Disconnected from focuser: %s", INDI_FOCUSER_NAME);
        StatusPrint(Message);
    }

}


void MainWindow::on_actionFocuserAdjust_triggered() {

    if (adjustFocuserDialog == nullptr) {
        adjustFocuserDialog = new AdjustFocuserDialog();
    }

    adjustFocuserDialog->ShowTheDialog(&FocuserSettings);
}


void MainWindow::on_DomeStopButton_clicked() {

    char Message[300];

    // Check if connected to dome

    if (! indiClient->isDomeConnected(INDI_DOME_NAME)) {
        sprintf(Message, "*** Warning - Can't stop dome. Dome %s NOT connected.", INDI_DOME_NAME);
        StatusPrint(Message);
    }

    indiClient->StopDome(INDI_DOME_NAME);
}


void MainWindow::on_ISPort1RadioButton_toggled(bool checked) {

    if (checked) return;
}


void MainWindow::on_ISPort2RadioButton_toggled(bool checked) {

    if (checked) return;
}


void MainWindow::on_ISPort3RadioButton_toggled(bool checked) {

    if (checked) return;
}


void MainWindow::on_ISPort4RadioButton_toggled(bool checked) {

    if (checked) return;
}


void MainWindow::on_actionConnect_To_Instr_Controller_triggered() {

    StatusPrint("*** Info - Connecting to instrument controller...");
    if (instrumentController->Connect()) {
        StatusPrint("*** Info - Should be connected...");
    } else {
        StatusPrint("*** Warning - an An error occurred, not connected");
    }
}


void MainWindow::on_actionDisconnect_From_Inst_Controller_triggered() {

    instrumentController->Disconnect();
    StatusPrint("*** Info - Should be disconnected.");
}


void MainWindow::on_ISPort1RadioButton_clicked(bool checked) {

    if (! checked) return;

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        ui->ISPort1RadioButton->setChecked(false);
        return;
    }

    char Message[160];
    sprintf(Message, "*** Info - Moving instrument selector to port 1 (%s)", ISPortNames[0]);
    StatusPrint(Message);

    instrumentController->ISMoveToPort(1);
    instrumentController->Release();
    StatusPrint("*** Info - Should be there...");
}


void MainWindow::on_ISPort2RadioButton_clicked(bool checked) {

    if (! checked) return;

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        ui->ISPort2RadioButton->setChecked(false);
        return;
    }

    char Message[160];
    sprintf(Message, "*** Info - Moving instrument selector to port 2 (%s)", ISPortNames[1]);
    StatusPrint(Message);

    instrumentController->ISMoveToPort(2);
    instrumentController->Release();
    StatusPrint("*** Info - Should be there...");

}


void MainWindow::on_ISPort3RadioButton_clicked(bool checked) {

    if (! checked) return;

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        ui->ISPort3RadioButton->setChecked(false);
        return;
    }

    char Message[160];
    sprintf(Message, "*** Info - Moving instrument selector to port 3 (%s)", ISPortNames[2]);
    StatusPrint(Message);

    instrumentController->ISMoveToPort(3);
    instrumentController->Release();
    StatusPrint("*** Info - Should be there...");
}


void MainWindow::on_ISPort4RadioButton_clicked(bool checked) {

    if (! checked) return;

    QElapsedTimer myTimer;
    bool gotIt = false;
    myTimer.start();
    do {
        if ((gotIt = instrumentController->Grab())) break;
        DoMainEvents();
    } while (myTimer.elapsed() < 5000.0);

    if (! gotIt) {
        StatusPrint("*** Warning - Instrument controller busy or not connected, try later");
        ui->ISPort4RadioButton->setChecked(false);
        return;
    }

    char Message[160];
    sprintf(Message, "*** Info - Moving instrument selector to port 4 (%s)", ISPortNames[3]);
    StatusPrint(Message);

    instrumentController->ISMoveToPort(4);
    instrumentController->Release();
    StatusPrint("*** Info - Should be there...");
}

void MainWindow::on_ClearStatusLogButton_clicked() {

    ui->StatusLogTextEdit->clear();
}


void MainWindow::on_actionPhotometry_Transforms_triggered() {

    if (photometryTransformsDialog == nullptr) {
        photometryTransformsDialog = new PhotometryTransformsDialog();
    }
    photometryTransformsDialog->ShowTheDialog();
}


void MainWindow::on_actionApply_Transforms_triggered() {

    INSTRUMENTSTAR *instrumentStarHead;

    instrumentStarHead = nullptr;

    // Load instrumental magnitudes to transform

    if (! loadInstrumentMags(&instrumentStarHead)) {
        return;
    }

    // Load transform coefficients

    if (! loadTransforms(&transCoeff, &airMass)) {
        return;
    }

    // Do transforms

    TransformToStandard(instrumentStarHead, &airMass, &transCoeff);

    // Write out transformed mags to required formated file

    writeTransformedPhotometry(instrumentStarHead, PHOTOMETRY_RECORD_TYPE::CCDAUTO);
}


bool MainWindow::IsOTAEast() {

    return ui->OTAEastRadioButton->isChecked();
}


bool MainWindow::IsOTAWest() {

    return ui->OTAWestRadioButton->isChecked();
}


void MainWindow::SetScopeStatusLabel(const char *text) {

    ui->ScopeStatusLabel->setText(text);
}

void MainWindow::on_actionCorrect_Image_Files_triggered() {

    if (correctImageFilesDialog == nullptr)
        correctImageFilesDialog = new CorrectImageFilesDialog();

    correctImageFilesDialog->ShowTheDialog();
}


bool MainWindow::OpenAndCalibrateImage() {

    char Message[300];
    bool Success;

    // Ask user to update calibration settings, darks, flats, etc.

    if (openCalibrateDialog == nullptr)
        openCalibrateDialog = new OpenCalibrateDialog;

    if (! openCalibrateDialog->ShowTheDialog(&singleSettings))
        return false;

    QFileDialog dialog(this, "Open File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", DEFAULT_IMAGE_DIRECTORY, "Images (*.fits)");
    QByteArray ba = fileName.toLocal8Bit();
    char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    sprintf(Message, "*** Info - Loading Image file: %s.", FileName);
    StatusPrint(Message);
    Success = readLight(FileName, &ccd->Image);
    if (! Success) {
        StatusPrint("*** Warning - Couldn't open image file...\n");
        return false;
    }
//    StatusPrint("*** Info - Removing hot pixels...\n");
//    removeHotPixels(&ccd->Image.light_frame);
    StatusPrint("*** Info - Calibrating image...\n");

    ccd->Image.saved = true;

    // Do required calibrations

    DoCalibrations(singleSettings.BiasDir, singleSettings.biasOption,
                   singleSettings.DarkDir, singleSettings.darkOption,
                   singleSettings.FlatDir, singleSettings.flatOption, ccd);

    StatusPrint("*** Info - Displaying image...\n");
    loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);

    return true;
}

void MainWindow::on_actionCalibrate_Images_triggered() {

    if (calibrateImagesDialog == nullptr) {
        calibrateImagesDialog = new CalibrateImagesDialog();
    }

    calibrateImagesDialog->ShowTheDialog();
}


bool MainWindow::OpenImage() {

    char Message[160];
    bool Success;

    QFileDialog dialog(this, "Open File");
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", DEFAULT_IMAGE_DIRECTORY, "Images (*.fits)");
    QByteArray ba = fileName.toLocal8Bit();
    char *FileName = ba.data();

    if (fileName == nullptr)
        return false;

    sprintf(Message, "*** Info - Loading Image file: %s.", FileName);
    StatusPrint(Message);
    Success = readLight(FileName, &ccd->Image);
    if (! Success) {
        StatusPrint("*** Warning - Couldn't open image file...\n");
        return false;
    }
//    StatusPrint("*** Info - Removing hot pixels...\n");
//    removeHotPixels(&ccd->Image.light_frame);
    StatusPrint("*** Info - Displaying image...\n");
    if (ccd->Image.DispAxis == 0) {
        loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
    } else {
        loadImageSpectra(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
    }
    ccd->Image.saved = true;

    return true;
}



void MainWindow::on_actionSort_Images_On_Quality_triggered() {

    if (sortImagesDialog == nullptr) {
        sortImagesDialog = new SortImagesDialog();
    }

    sortImagesDialog->ShowTheDialog();
}


void MainWindow::on_actionAnalyze_Focus_Data_triggered() {

    if (analyzeFocusDataDialog == nullptr) {
        analyzeFocusDataDialog = new AnalyzeFocusDataDialog();
    }

    analyzeFocusDataDialog->ShowTheDialog();
}


STANDARDSTAR *MainWindow::loadAAVSOFieldStars(double RA, double DEC, int FOV, double limitMag, char *format, char *special) {

    QUrlQuery query;
    char buffer[80], Message[500];

    // Form aavso chart web query

    sprintf(buffer, "%lf", RA*360.0/24.0);  // convert to degrees
    query.addQueryItem("ra", buffer);
    sprintf(buffer, "%lf", DEC);
    query.addQueryItem("dec", buffer);
    sprintf(buffer, "%i", FOV);
    query.addQueryItem("fov", buffer);
    sprintf(buffer, "%lf", limitMag);
    query.addQueryItem("maglimit", buffer);
    query.addQueryItem("special", special);
    query.addQueryItem("format", format);

    QUrl url("https://app.aavso.org/vsp/api/chart/");
    url.setQuery(query);

    // Send Get request and wait for response

    GotAAVSOResponse = false;

    QNetworkAccessManager* mNetworkManager = new QNetworkAccessManager(this);
    connect(mNetworkManager, SIGNAL(finished(QNetworkReply*)), this, SLOT(onNetworkReply(QNetworkReply*)));
    mNetworkManager->get(QNetworkRequest(url));

    QElapsedTimer myTimer;
    myTimer.start();
    while ((! GotAAVSOResponse) && (myTimer.elapsed() < 20000)) {
        DoMainEvents();
    }

    if (! GotAAVSOResponse) {
        StatusPrint("*** Warning - Timed out waiting for AAVSO web query result (on_LoadStandardsButton_clicked");
        return nullptr;
    }

    // Count how many stars in the field and report...

    QJsonArray standardPhotometry = standardFieldJSon["photometry"].toArray();
    int nStars = standardPhotometry.count();
    sprintf(Message, "*** Info - %i stars in standard field", nStars);
    StatusPrint(Message);

    // Extract photometry

        // Clear out any standard stars

    STANDARDSTAR *ssptr = standardStarHead;
    STANDARDSTAR *next;
    while (ssptr != NULL) {
        next = ssptr->next;
        free(ssptr);
        ssptr = next;
    }
    standardStarHead = nullptr;

        // Extract a standard star & insert into list

    int numStarsPassingCuts = 0;
    for (int i=0; i<nStars; i++) {
        QJsonObject star = standardPhotometry[i].toObject();

        // Extract RA

        QString raString = star["ra"].toString();
        QByteArray ba = raString.toLocal8Bit();
        char *buffer = ba.data();
        int hours, degs, mins;
        double secs, raHours, decDegs;
        sscanf(buffer, "%d:%d:%lf", &hours, &mins, &secs);
        ConvertHMStoRA(hours, mins, secs, &raHours);

        // Extract DEC

        QString decString = star["dec"].toString();
        ba = decString.toLocal8Bit();
        buffer = ba.data();
        sscanf(buffer, "%d:%d:%lf", &degs, &mins, &secs);
        ConvertDMStoDEC(degs, mins, secs, &decDegs);

        // AUID of star

        QString auidString = star["auid"].toString();
        ba = auidString.toLocal8Bit();
        char *AUID = ba.data();
        int label = star["label"].toInt();

        // Extract photometry

        double BMag, VMag, RMag, IMag;
        double BMagErr, VMagErr, RMagErr, IMagErr;
        QJsonArray bands = star["bands"].toArray();
        BMag = VMag = RMag = IMag = -999.0;
        BMagErr = VMagErr = RMagErr = IMagErr = -999.0;
        for (int iband=0; iband<bands.count(); iband++) {
            QJsonObject band = bands[iband].toObject();
            if (band["band"] == QString("B")) {
                BMag = band["mag"].toDouble();
                BMagErr = band["error"].toDouble();
            } else if (band["band"] == QString("V")) {
                VMag = band["mag"].toDouble();
                VMagErr = band["error"].toDouble();
            } else if (band["band"] == QString("Rc")) {
                RMag = band["mag"].toDouble();
                RMagErr = band["error"].toDouble();
            } else if (band["band"] == QString("Ic")) {
                IMag = band["mag"].toDouble();
                IMagErr = band["error"].toDouble();
            }
        }

        if ((BMag > limitMag) || (VMag > limitMag))
            continue;

        // Make new standard star with this info & place in list

        STANDARDSTAR *newPtr;
        newPtr = (STANDARDSTAR *) malloc(sizeof(STANDARDSTAR));
        if (newPtr == nullptr) {
            StatusPrint("*** Warning - Can't allocate memory for standard star (on_LoadStandardsButton_clicked)");
            return standardStarHead;
        }
        newPtr->ra = raHours;
        newPtr->dec = decDegs;
        strncpy(newPtr->AUID, AUID, sizeof(newPtr->AUID));
        newPtr->label = label;
        newPtr->mags[0] = BMag;  newPtr->magErrs[0] = BMagErr;
        newPtr->mags[1] = VMag;  newPtr->magErrs[1] = VMagErr;
        newPtr->mags[2] = RMag;  newPtr->magErrs[2] = RMagErr;
        newPtr->mags[3] = IMag;  newPtr->magErrs[3] = IMagErr;
        newPtr->prev = newPtr->next = nullptr;

        if (standardStarHead == nullptr) {
            standardStarHead = newPtr;
        } else {
            newPtr->next = standardStarHead;
            standardStarHead->prev = newPtr;
            standardStarHead = newPtr;
        }
        numStarsPassingCuts++;
    }

    sprintf(Message, "*** Info - # of standard stars in field passing cuts: %i\n", numStarsPassingCuts);

    return standardStarHead;
}


#define RESPONSE_OK 200
#define RESPONSE_ERROR 1
#define RESPONSE_BAD_REQUEST 2


void MainWindow::onNetworkReply(QNetworkReply* reply) {

    if(reply->error() == QNetworkReply::NoError) {
        int httpstatuscode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toUInt();
        switch(httpstatuscode) {
            case RESPONSE_OK:
                standardFieldJSon = QJsonDocument::fromJson(reply->readAll()).object();
                GotAAVSOResponse = true;
            break;
        case RESPONSE_ERROR:
            break;
        case RESPONSE_BAD_REQUEST:
            break;
        default:
            break;
        }
    }

    reply->deleteLater();
}

void MainWindow::on_actionLoad_Photometry_Transforms_triggered() {

    loadTransforms(&transCoeff, &airMass);
}


void MainWindow::on_actionTransform_Diff_Phot_triggered() {

    char Message[500];
    bool Success;
    DIFFPHOTSET diffPhotSet;

    Q_UNUSED(Message);

    // Might use photometry transform dialog, so make sure its defined

    if (photometryTransformsDialog == nullptr) {
        photometryTransformsDialog = new PhotometryTransformsDialog();
    }

    // Check if we have transform coefficents

    if (! photometryTransformsDialog->AreTransformsValid()) {
        loadTransforms(photometryTransformsDialog->GetTranscoeff(), photometryTransformsDialog->GetAirMassCoeff());
    }

    // Load Instrument Mags (photometry)

    Success = loadDiffInstrumentMags(&diffPhotSet);
    if (! Success) {
        StatusPrint("*** Warning - Couldn't load instrumental magnitudes from photometry file");
        return;
    }

    // Ask if we should compute airmass coeffs

    int answer = yesNoDialog->ShowTheDialog("Compute new airmass coefficents?");
    if (answer == CANCEL) return;
    if (answer == YES) {

        // Determine Airmass coefficients

        photometryTransformsDialog->ShowTheDialog();
        Success = photometryTransformsDialog->ComputeAirMassCoeffFromDiff(&diffPhotSet);
        if (! Success) {
            StatusPrint("*** Warning - Failed to compute airmass coefficients");
            return;
        }
    }

    // Compute zero Airmass mags

    Success = ComputeZeroAirmassMagsDiff(&diffPhotSet, photometryTransformsDialog->GetAirMassCoeff());
    if (! Success) {
        StatusPrint("*** Warning - Failed to compute zero airmass magnitudes");
        return;
    }

        // Show user results

    StatusPrint("\n*** Info - Results for zero airmass mags:");
    int hours, mins;
    double secs;
    DIFFPHOT *dpPtr = diffPhotSet.head;
    while (dpPtr != nullptr) {
        for (int iStar=0; iStar<diffPhotSet.numStars; iStar++) {
            DIFFSTAR *sPtr = &diffPhotSet.stars[iStar];
            ConvertRAtoHMS(dpPtr->UT, &hours, &mins, &secs);
            sprintf(Message, "%20s %02d:%02d:%02d %13.5lf %7.3f +/- %6.3f %6.4f %c %20s",
                    sPtr->AUID, hours, mins, int(secs), dpPtr->HJD, dpPtr->zeroAMMags[iStar], dpPtr->zeroAMMagErrs[iStar],
                    dpPtr->airMass, dpPtr->Filter, dpPtr->imageFileName);
            StatusPrint(Message);
        }
        dpPtr = dpPtr->next;
    }

    // If have transform coefficients then transform to standard mag scale


    // If don't have transform coefficients then use comp star mags to compute var mag.


    // Write out new mags in requested format

}


void MainWindow::on_actionCalibrate_Instrument_Selector_triggered() {

    if (calibrateInstrumentSelector == nullptr) {
        calibrateInstrumentSelector = new CalibrateInstrumentSelectorDialog();
    }

}


void MainWindow::on_actionUnpark_Dome_triggered() {

    indiClient->ParkUnParkDome(INDI_DOME_NAME, false);
}


void MainWindow::on_actionPark_Dome_triggered() {

    indiClient->ParkUnParkDome(INDI_DOME_NAME, true);
}


void MainWindow::on_actionSet_Image_Orientation_triggered() {

    setImageOrientationDialog->ShowTheDialog();
}


void MainWindow::on_actionExpose_Spectra_Cal_Frames_triggered() {

    if (spectraCalDialog == nullptr) {
        spectraCalDialog = new SpectraCalDialog();
    }
    spectraCalDialog->ShowTheDialog(&spectraCalFrameSettings);
}


void MainWindow::on_actionExpose_Spectra_Frames_triggered() {

    if (spectraObjectDialog == nullptr) {
        spectraObjectDialog = new SpectraObjectDialog();
    }
    spectraObjectDialog->ShowTheDialog(&spectraSeriesSettings);
}


