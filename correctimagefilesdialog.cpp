#include "correctimagefilesdialog.h"
#include "ui_correctimagefilesdialog.h"
#include <QFileDialog>
#include "defines.h"
#include "mainwindow.h"
#include "doroutines.h"
#include "externs.h"

extern MainWindow *mainWindow;

CorrectImageFilesDialog::CorrectImageFilesDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CorrectImageFilesDialog) {
    ui->setupUi(this);

}


CorrectImageFilesDialog::~CorrectImageFilesDialog() {

    delete ui;
}

void CorrectImageFilesDialog::ShowTheDialog() {

    show();
}


void CorrectImageFilesDialog::on_CloseButton_clicked() {

    hide();
}


void CorrectImageFilesDialog::on_StartButton_clicked() {

    bool CorrectFileImage;
    bool CorrectRADEC;
    bool CorrectObjectName;
    bool isRaw;
    QString dir;
    char buffer[160], Message[600], raStr[40], decStr[40], objName[80];
    char dirName[200], fileName[400], newFileName[400], baseName[80];
    int startSeqNum, nItems, hours, degs, raMins, decMins;
    int curSeqNum, lastSeqNum, numWrote;
    double raSecs, decSecs, saveScopeRA, saveScopeDEC;
    OBJECT objectInfo;

    // Turn off Main Status updating

    DontUpdate = true;

    // Get which attributes to correct

    CorrectFileImage = ui->CorrectFileNameCheckBox->isChecked();
    CorrectRADEC = ui->CorrectRAAndDecCheckBox->isChecked();
    CorrectObjectName = ui->CorrectObjectNameCheckBox->isChecked();

    // Get user's (my) changes

        // For file name changes

    startSeqNum = 0;
    if (CorrectFileImage) {
        strncpy(buffer, qPrintable(ui->StartSeqNumLineEdit->text()), sizeof(buffer)-1);
        nItems = sscanf(buffer, "%i", &startSeqNum);
        if (nItems != 1) {
            sprintf(Message, "*** Warning - Bad format in starting sequence #: %s (on_StartButton_clicked)", buffer);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
        if ((startSeqNum < 0) || (startSeqNum > 999)) {
            sprintf(Message, "*** Warning - Bad value for starting sequence #: %d (on_StartButton_clicked)", startSeqNum);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
        strncpy(baseName, qPrintable(ui->BaseNameLineEdit->text()), sizeof(baseName)-1);
    }

        // For RA & DEC changes

    if (CorrectRADEC) {

            // Get RA

        strncpy(raStr, qPrintable(ui->RAEditLine->text()), sizeof(raStr)-1);
        nItems = sscanf(raStr, "%02d:%02d:%lf", &hours, &raMins, &raSecs);
        if (nItems != 3) {
            sprintf(Message, "*** Warning - Bad format in RA: %s (on_StartButton_clicked)", raStr);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
        if ((hours < 0) || (hours > 23) || (raMins < 0) || (raMins > 59) ||
            (raSecs < 0.0) || (raSecs > 59.999)) {
            sprintf(Message, "*** Warning - Bad value for starting RA: %s (on_StartButton_clicked)", raStr);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }

            // Get DEC

        strncpy(decStr, qPrintable(ui->RAEditLine->text()), sizeof(decStr)-1);
        nItems = sscanf(decStr, "%02d:%02d:%lf", &degs, &decMins, &decSecs);
        if (nItems != 3) {
            sprintf(Message, "*** Warning - Bad format in DEC: %s (on_StartButton_clicked)", decStr);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
        if ((degs < -90) || (degs > 90) || (decMins < 0) || (decMins > 59) ||
            (decSecs < 0.0) || (decSecs > 59.999)) {
            sprintf(Message, "*** Warning - Bad value for starting DEC: %s (on_StartButton_clicked)", decStr);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
    }

        // For Object name

    if (CorrectObjectName) {
        strncpy(objName, qPrintable(ui->ObjectNameLineEdit->text()), sizeof(objName)-1);
        if (! GetObjectInfo(objName, &objectInfo)) {
            sprintf(Message, "*** Warning - Can't find object: %s (on_StartButton_clicked)", objName);
            mainWindow->StatusPrint(Message);
            DontUpdate = false;
            return;
        }
    }

    // Get list of image files to process

    strncpy(dirName, qPrintable(ui->DirLineEdit->text()), sizeof(dirName)-1);
    sprintf(Message, "*** INFO - Starting batch image processing in dir: %s\n", dirName);
    mainWindow->StatusPrint(Message);

    // RA & DEC for image files is either from "object" or scope, so save scope & use it

    saveScopeDEC = saveScopeRA = 0;
    if (CorrectRADEC) {
        saveScopeRA = ScopeRA;
        saveScopeDEC = ScopeDEC;
        ScopeRA = hours + raMins/60.0 + raSecs/3600.0;
        ScopeDEC = abs(degs) + decMins/60.0 + decSecs/3600.0;
        if (degs < 0)
            ScopeDEC = - ScopeDEC;
    }

    /* Get a list of fits files in directory */

    dir = QString(dirName);
    QDir directory(dir);
    if (! directory.mkdir("Working")) {
        sprintf(Message, "*** Warning - Can't make 'Working' directory in %s (on_StartButton_clicked).", dirName);
        mainWindow->StatusPrint(Message);
        DontUpdate = false;
        return;
    }
    QStringList files = directory.entryList(QStringList() << "*.fits", QDir::Files);

    int seqNum = startSeqNum-1;
    lastSeqNum = -1;
    numWrote = 0;
    for (int iFile=0; iFile<files.length(); iFile++) {
        strncpy(fileName, directory.absoluteFilePath(files.at(iFile)).toLocal8Bit().constData(), sizeof(fileName)-1);
        sprintf(Message, "*** INFO - Processing fits file: %s\n", fileName);
        mainWindow->StatusPrint(Message);
        readLight(fileName, &ccd->Image);

        // Do any required internal corrections

        if (CorrectObjectName) {
            strncpy(ccd->Image.ObjectName, objName, sizeof(ccd->Image.ObjectName));
        }

        if (CorrectFileImage) {
            char *cPtr = strrchr(fileName, '.');
            cPtr -= 3;
            if (strstr(cPtr,"raw") != nullptr) {
                cPtr -= 4;
//                isRaw = true;
            } else {
                cPtr -= 1;
//                isRaw = false;
            }
            isRaw = ui->IsRawCheckBox->isChecked();
            sscanf(cPtr, "%d", &curSeqNum);
            if (curSeqNum != lastSeqNum) {
                seqNum++;
                lastSeqNum = curSeqNum;
            }
            if (isRaw)
                sprintf(newFileName, "%s/Working/%s%03d%sraw.fits", dirName, baseName, seqNum, ccd->Image.Filter);
            else
                sprintf(newFileName, "%s/Working/%s%03d%s.fits", dirName, baseName, seqNum, ccd->Image.Filter);
        } else {
            char *cPtr = strrchr(fileName, '/');
            if (cPtr == nullptr) {
                sprintf(Message, "*** Fatal - Can't file '/' in file name: %s (on_StartButton_clicked)", fileName);
                mainWindow->StatusPrint(Message);
                DontUpdate = false;
                return;
            }
            sprintf(newFileName, "%s/Working/%s", dirName, cPtr);
        }
        writeFITS(&ccd->Image, LIGHT_INDEX, newFileName, ccd->Image.ObjectName);
        numWrote++;
        sprintf(Message, "*** Info - Wrote image file: %s", newFileName);
        mainWindow->StatusPrint(Message);
        DoMainEvents();
    }

    sprintf(Message, "*** Info - Wrote out %d image files", numWrote);
    mainWindow->StatusPrint(Message);

    // Restore scope RA & DEC

    if (CorrectRADEC) {
        ScopeRA = saveScopeRA;
        ScopeDEC = saveScopeDEC;
    }

    DontUpdate = false;
}


void CorrectImageFilesDialog::on_SelectDirButton_clicked() {

    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Image Directory"),
                                                    lastDirUsed,
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->DirLineEdit->setText(dir);
    strncpy(lastDirUsed, qPrintable(dir), sizeof(lastDirUsed));
}

