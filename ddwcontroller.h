#ifndef DDWCONTROLLER_H
#define DDWCONTROLLER_H

#include <QObject>
#include <QtSerialPort>
#include <QSerialPortInfo>
#include "types.h"

#define NUMBER_OF_DEC_BINS 13
#define MAX_NUM_CAL_PTS 13
#define ORDER_OF_POLY 4

class DDWController : public QObject
{
    Q_OBJECT
public:
    explicit DDWController(QObject *parent = nullptr);
    ~DDWController();

    bool Connect();
    bool SendDDWText(const char *text);
//    bool GetDDWGinfResponse(DDW_INFO *ddwInfoPtr, int timeOutMS);
    bool ParseDDWInfo(char *readLine, DDW_INFO *ddwInfo);
//    int GetDDWText(char *text, int MaxNumBytes, int timeOutMS);
    bool ClearAllInput();
    int GetDomeAzimuth();
    int GetSlitPosition();
    int GetDSRState();
    void STOP();
    bool Disconnect();
    bool isConnected();
    bool isDomeHome(bool *DomeHome);
    bool isDomeLinked();
    bool SendDomeHome();
    bool OpenDomeShutter();
    bool CloseDomeShutter();
    bool GetDomeStatus();
    bool MoveDomeAbsAzi(double azimuth);
    bool LinkDomeToScope(bool LinkIt);
    bool Grab();
    bool Release();
    double CalcDomeAzFromScope(double scopeHA, double scopeDEC, bool OTAWest);

signals:

public slots:

    void processDDWText();
    void watchDog();

private:
    QSerialPort *serialPortPtr;
    QSerialPortInfo serialPortInfo;
    QTimer *inputTimer;
    QTimer *watchDogTimer;
    bool DDWInfoUpdated;
    bool Available;
    bool serialPortFound;
    bool domeHome;
    bool domeLinked;
    unsigned short DSRInterlock;
    double shutterOpenCloseTime;
    double shutterPercentOpen;
    double domeCountsPerDegreeCW;
    double domeCurrentAzimuth;
    int shutterCurrentValue;
    DDW_INFO ddwInfo;
    char readBuffer[DDW_MAX_NUM_LINES][DDW_MAX_NUM_CHARS];
    int numLines;
    int numChars;

    // -5 to 0, 0 to 10, 10 to 20, 20 to 30, 30 to 35, 35 to 40, 40 to 45, 45 to 50, 50 to 60, 60 to 70, 70 to 80, 80 to 85, 85 to 90
    int MapDECToIndex[95]={0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,5,5,5,5,5,6,6,6,6,6,7,7,7,7,7,8,8,8,8,8,8,8,8,8,8,
                          9,9,9,9,9,9,9,9,9,9,10,10,10,10,10,10,10,10,10,10,11,11,11,11,11,12,12,12,12,12};

    // HAs -> -12 -> 0
    int DomeScopeCals[NUMBER_OF_DEC_BINS][MAX_NUM_CAL_PTS]={
        //-12   -11   -10    -9    -8    -7    -6    -5    -4    -3    -2    -1     0
        {-999, -999, -999, -999, -999, -999, -999, -999, -999, -999,  165,  186, -999},   // DEC -5
        {-999, -999, -999, -999, -999, -999, -999, -999, -999,  140,  159,  185,  209},   // DEC  0
        {-999, -999, -999, -999, -999, -999, -999, -999,  117,  130,  151,  181,  214},   // DEC 10
        {-999, -999, -999, -999, -999, -999, -999, -999,   92,  117,  141,  183,  228},   // DEC 20
        {-999, -999, -999, -999, -999, -999, -999,   82,   87,   98,  115,  200,  244},   // DEC 30
        {-999, -999, -999, -999, -999, -999,   70,   75,   81,   87,   93,  223,  259},   // DEC 35
        {-999, -999, -999, -999, -999, -999,   66,   69,   71,   73,   69,  -41,  -68},   // DEC 40
        {-999, -999, -999, -999, -999, -999,   61,   63,   63,   60,   54,  -20,  -50},   // DEC 45
        {-999, -999, -999, -999, -999, -999,   54,   54,   52,   45,   35,  -14,  -42},   // DEC 50
        {-999, -999, -999, -999, -999,   41,   42,   40,   34,   26,    9,  -14,  -27},   // DEC 60
        {-999, -999, -999, -999, -999,   28,   27,   23,   16,    6,   -5,  -15,  -26},   // DEC 70
        {-999, -999, -999, -999,   23,   18,   14,    9,    4,   -4,  -10, -999, -999},   // DEC 80
        {-999, -999, -999,   18,   15,   11,    5,    1,   -6,  -10, -999, -999, -999}   // DEC 85
    };

    double DomeScopeCalsDecs[NUMBER_OF_DEC_BINS] =
                        {-5.0, 0.0, 10.0, 20.0, 30.0, 35.0, 40.0, 45.0, 50.0, 60.0, 70.0, 80.0, 85.0};

};

#endif // DDWCONTROLLER_H
