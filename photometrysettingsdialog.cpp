#include "photometrysettingsdialog.h"
#include "ui_photometrysettingsdialog.h"
#include <QFileDialog>
#include "externs.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "defines.h"

extern MainWindow *mainWindow;

PhotometrySettingsDialog::PhotometrySettingsDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PhotometrySettingsDialog)
{
    ui->setupUi(this);
    this->setWindowFlags(this->windowFlags() & ~Qt::WindowStaysOnTopHint);

}

PhotometrySettingsDialog::~PhotometrySettingsDialog()
{
    delete ui;
}

void PhotometrySettingsDialog::on_SelectLogFolderButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Photometry Log Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);

    strncpy(photometrySettings.logDir,qPrintable(dir), sizeof(photometrySettings.logDir));
    SetLogDirTextEdit(photometrySettings.logDir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

void PhotometrySettingsDialog::on_StartBatchButton_clicked() {

    char *cptr, Message[500], dirName[MAX_DIR_CHARS], fileName[MAX_FILENAME_CHARS];
    int nFiles, success, answer, iFile, MaxiFile, numStars;
    bool reTry, AcceptPartial;

    // Hide the dialog box to make room to process batch images

    hide();

    // Get photometry settings

    GetPhotometrySettingsDialogValues();
    strncpy(CurrentImageFileName, ccd->Image.FileName, sizeof(CurrentImageFileName));
    cptr = strrchr(CurrentImageFileName, '/');
    if (cptr == nullptr) {
        mainWindow->StatusPrint("*** WARNING - Can't extract current directory...\n");
        mainWindow->StatusPrint("              Aborting batch image processing...\n");
        return;
    }
    strncpy(dirName, CurrentImageFileName, sizeof(dirName));
    dirName[(cptr-CurrentImageFileName)+1] = 0;
    QString *dir = new QString(dirName);

    // if autofind is set, define defineListDialog so we can use its routines

    if (photometrySettings.autoFind) {
        if (defineListDialog == nullptr) {
            defineListDialog = new DefineListDialog();
        }
    }

    sprintf(Message, "*** INFO - Starting batch image processing in dir: %s\n", dirName);
    mainWindow->StatusPrint(Message);

    nFiles = 0;

    /* Get a list of fits files in directory */

    QDir directory(*dir);
    QStringList files = directory.entryList(QStringList() << "*.fits", QDir::Files);

    reTry = false;
    UserStopBatch = false;
    iFile = -1;
    MaxiFile = files.length();

    // Main loop over all files in directory

    AcceptPartial = true;
    do {
        if (! reTry) {  // not retrying previous image, get new image
            iFile++;
            if (iFile >= MaxiFile)
                break;
            strncpy(fileName, directory.absoluteFilePath(files.at(iFile)).toLocal8Bit().constData(), sizeof(fileName));
            sprintf(Message, "*** INFO - Processing fits file: %s\n", fileName);
            mainWindow->StatusPrint(Message);
            readLight(fileName, &ccd->Image);

            // Do required calibrations

            if (photometrySettings.CalibrateImages) {
                DoCalibrations(singleSettings.BiasDir, singleSettings.biasOption,
                               singleSettings.DarkDir, singleSettings.darkOption,
                               singleSettings.FlatDir, singleSettings.flatOption, ccd);
            }

            loadImageImaging(ccd->Image.light_frame.frame, ccd->Image.light_frame.w, ccd->Image.light_frame.h);
            ccd->Image.saved = true;
            if (isUseAstrometryCheckBoxChecked()) {
                if (! doPlateSolutionAstrometryNet()) {
                    if (ccd->Image.plateSolution.status != 0) {
                        if (plateSolution.status == 0) {
                            memcpy(&ccd->Image.plateSolution, &plateSolution, sizeof(plateSolution));
                            doUpdatePlateSolution();
                        } else {
                            sprintf(Message, "*** Warning - Can't get a plate solution for: %s\n", fileName);
                            mainWindow->StatusPrint(Message);
                            sprintf(Message, "*** Warning - Skipping file: %s", fileName);
                            reTry = false;
                            continue;
                        }
                    }
                }
            }

        } else {  // retrying previous image

            sprintf(Message, "*** INFO - ReProcessing fits file: %s\n", fileName);
            mainWindow->StatusPrint(Message);
            reTry = false;
        }

        if (photometrySettings.Interactive) {
            do {
                answer = MessageBox("Want to measure this image (Yes=yes, No=skip, Cancel=abort)?", YESNO, false);
            } while (answer == NOANSWER);
            if (answer == CANCEL)
                return;
            else if (answer == NO) {
                reTry = false;
                continue;
            }
        }

        // Update list star positions for this image or find new ones if autofind

        if (photometrySettings.autoFind) {
            int numStars;
            success = defineListDialog->doAutoDefine(&numStars);
        } else if (defineListDialog->StarListDefinedFromStandard) {
            numStars = StandardStarsToStarList(mainWindow->standardStarHead, &CurrentStarList);
            sprintf(Message, "*** Info - Updated standard star list to %d stars", numStars);
            mainWindow->StatusPrint(Message);
            currentImageWindow->ClearMarkedStarList();
            success = updateListStars(&ccd->Image, CurrentStarList);
        } else {
            success = updateListStars(&ccd->Image, CurrentStarList);
        }

            // Stars shifted?  Ask user what to do...

        if (! success) {
            sprintf(Message, "*** WARNING - Update starlist failed at file: %s\n", fileName);
            mainWindow->StatusPrint(Message);

            answer = yesNoDialog->ShowTheDialog("Want to adjust star list or accept current star list updates "
                                                "(Yes=Adjust, No=Accept, Cancel=Abort)?");

            if (answer == YES) {
                if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTIMAGEWINDOW)) {
                    return;
                }
                continue;
            } else if (answer == CANCEL) {
                return;
            }
        }

        success = measureListStars(&ccd->Image, CurrentStarList);
        if ((! success) && (! photometrySettings.autoFind) && (! AcceptPartial)) {
            sprintf(Message, "*** WARNING - Problem with photometry at file: %s\n", fileName);
            mainWindow->StatusPrint(Message);
            if (! AdjustListStars(&ccd->Image, &CurrentStarList, &reTry, CURRENTIMAGEWINDOW)) {
                return;
            }
            continue;
        }
        nFiles++;
        usleep(1000);
//        DoMainEvents();
    } while (! UserStopBatch);

    if (UserStopBatch) {
        sprintf(Message, "*** INFO - User stopped  batch image processing at file #%d.\n", nFiles);
    } else {
        sprintf(Message, "*** INFO - Finished batch image processing of %d files.\n", nFiles);
    }
    mainWindow->StatusPrint(Message);

    return;
}


void PhotometrySettingsDialog::on_StopBatchButton_clicked() {

    UserStopBatch = true;
}

void PhotometrySettingsDialog::on_OkayButton_clicked() {

    GetPhotometrySettingsDialogValues();
    hide();
}

void PhotometrySettingsDialog::on_CancelButton_clicked() {

    hide();
}


void PhotometrySettingsDialog::SetLogDirTextEdit(const char *text) {

    ui->LogFolderTextEdit->clear();
    ui->LogFolderTextEdit->appendPlainText(text);
    ui->LogFolderTextEdit->moveCursor(QTextCursor::EndOfLine);
}


bool PhotometrySettingsDialog::isUseAstrometryCheckBoxChecked() {

    return ui->UseAstrometryCheckBox->isChecked();
}


void PhotometrySettingsDialog::SetAperatureRadiusSpinBox(double value) {

    ui->AperatureRadiusDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetAperatureRadiusFWHMSpinBox(double value) {

    ui->AperatureRadiusFWHMDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetFWHMRadioButton(bool state) {

    ui->FWHMMultipleRadioButton->setChecked(state);
}


void PhotometrySettingsDialog::SetZeroPointMagSpinBox(double value) {

    ui->ZeroPointMagDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetFindRadiusSpinBox(double value) {

    ui->FindRadiusDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetMinPeakSpinBox(int value) {

    ui->MinPeakSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetMaxPeakSpinBox(int value) {

    ui->MaxPeakSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetMinFWHMSpinBox(double value) {

    ui->MinFWMDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetMaxFWHMSpinBox(double value) {

    ui->MaxFWHMDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetMinSeparationSpinBox(int value) {

    ui->MinSeparationSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetSkySigmaCut(double value) {

    ui->SkySigmaCutDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetSkyInnerRadiusSpinBox(double value) {

    ui->SkyInnerRadiusDoubleSpinBox->setValue(value);
}


void PhotometrySettingsDialog::SetSkyOuterRadiusSpinBox(double value) {

    ui->SkyOuterRadiusDoubleSpinBox->setValue(value);
}

void PhotometrySettingsDialog::SetLogFileBaseNameTextEdit(const char *text) {

    ui->LogBaseNameTextEdit->clear();
    ui->LogBaseNameTextEdit->appendPlainText(text);
}


void PhotometrySettingsDialog::SetCCDAutoFormatCheckBox(bool state) {

    ui->CCDAutoFormatCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetAAVSOFormatCheckBox(bool state) {

    ui->AAVSOFormatCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetPlotResultsCheckBox(bool state) {

    ui->PlotResultsCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetAutoFindCheckBox(bool state) {

    ui->AutoFindCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetCalibrateCheckBox(bool state) {

    ui->CalibrateCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetOffsetSkyCheckBox(bool state) {

    ui->OffsetSkyCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::SetInteractiveCheckBox(bool state) {

    ui->InteractiveCheckBox->setChecked(state);
}


void PhotometrySettingsDialog::ShowTheDialog() {

    show();
}


double PhotometrySettingsDialog::GetAperatureRadiusSpinBox() {

    return ui->AperatureRadiusDoubleSpinBox->value();
}


double PhotometrySettingsDialog::GetAperatureRadiusFWHMSpinBox() {

    return ui->AperatureRadiusFWHMDoubleSpinBox->value();
}


bool PhotometrySettingsDialog::GetFWHMRadioButton() {

    return ui->FWHMMultipleRadioButton->isChecked();
}


double PhotometrySettingsDialog::GetZeroPointMagSpinBox() {

    return ui->ZeroPointMagDoubleSpinBox->value();
}


double PhotometrySettingsDialog::GetFindRadiusSpinBox() {

    return ui->FindRadiusDoubleSpinBox->value();
}


int PhotometrySettingsDialog::GetMinPeakSpinBox() {

    return ui->MinPeakSpinBox->value();
}


int PhotometrySettingsDialog::GetMaxPeakSpinBox() {

    return ui->MaxPeakSpinBox->value();
}


double PhotometrySettingsDialog::GetMinFWHMSpinBox() {

    return ui->MinFWMDoubleSpinBox->value();
}


double PhotometrySettingsDialog::GetMaxFWHMSpinBox() {

    return ui->MaxFWHMDoubleSpinBox->value();
}


int PhotometrySettingsDialog::GetMinSeparationSpinBox() {

    return ui->MinSeparationSpinBox->value();
}


double PhotometrySettingsDialog::GetSkyInnerRadiusSpinBox() {

    return ui->SkyInnerRadiusDoubleSpinBox->value();
}


double PhotometrySettingsDialog::GetSkyOuterRadiusSpinBox() {

    return ui->SkyOuterRadiusDoubleSpinBox->value();
}


double PhotometrySettingsDialog::GetSkySigmaCut() {

    return ui->SkySigmaCutDoubleSpinBox->value();
}


bool PhotometrySettingsDialog::GetPlotResultsCheckBox() {

    return ui->PlotResultsCheckBox->isChecked();
}


bool PhotometrySettingsDialog::GetAutoFindCheckBox() {

    return ui->AutoFindCheckBox->isChecked();
}


bool PhotometrySettingsDialog::GetOffsetSkyCheckBox() {

    return ui->OffsetSkyCheckBox->isChecked();
}


void PhotometrySettingsDialog::GetLogFileBaseNameTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->LogBaseNameTextEdit->toPlainText()), len);
}


void PhotometrySettingsDialog::GetLogDirTextEdit(char *text, size_t len) {

    strncpy(text, qPrintable(ui->LogFolderTextEdit->toPlainText()), len);
}


bool PhotometrySettingsDialog::GetCCDAutoFormatCheckBox() {

    return ui->CCDAutoFormatCheckBox->isChecked();
}


bool PhotometrySettingsDialog::GetAAVSOFormatCheckBox() {

    return ui->AAVSOFormatCheckBox->isChecked();
}


bool PhotometrySettingsDialog::GetCalibrateCheckBox() {

    return ui->CalibrateCheckBox->isChecked();
}


bool PhotometrySettingsDialog::GetInteractiveCheckBox() {

    return ui->InteractiveCheckBox->isChecked();
}


void PhotometrySettingsDialog::on_ShowPlotButton_clicked() {

    if (photometryPlotWindow == nullptr) {
        photometryPlotWindow = new PhotometryPlotWindow();
    }

    photometryPlotWindow->ShowTheWindow();
}

double PhotometrySettingsDialog::GetFailFindPercent() {

    return ui->FailFindPercentDoubleSpinBox->value();
}

void PhotometrySettingsDialog::SetFailFindPercent(double percent) {

    ui->FailFindPercentDoubleSpinBox->setValue(percent);
}
