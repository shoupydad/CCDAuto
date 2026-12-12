#ifndef INSTRUMENTCONTROLLER_H
#define INSTRUMENTCONTROLLER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>

class InstrumentController
{
public:
    InstrumentController();
    ~InstrumentController();
    bool MCOpen();
    bool MCClose();
    bool MCGetStatus(char *status, int len);
    bool Connect();
    void Disconnect();
    bool isConnected();
    bool ISHome();
    bool ISIsHome();
    bool ISMoveToPort(short port);
    bool ISMoveRelative(int numSteps);
    bool ISGetPort(int *port);
//    bool ISSetPortPosition(int port, int position);
//    bool ISGetPortPosition(int port, int *position);
    bool CMHome();
    bool CMIsHome(int motorNum);
    bool CMMoveToPosition(int *positions);
    bool CMMoveRelative(int *numSteps);
    bool ACTurnOn(int outlet);
    bool ACTurnOff(int outlet);
    bool ACGetState(int *state);
    bool SPLampOn();
    bool SPLampOff();
    bool SPSetWavelengthMicrometer(double wavelength);
    bool SPGetWavelengthSource(int *wavelength, bool *SourceOn);
    bool Grab();
    void Release();

private:
    bool Init();
    bool SendCommand(const char *command, char *response, int MaxNumBytes, int wait_mSecs);
    bool Available;
    bool serialPortFound;
    QSerialPort *serialPortPtr;
    QSerialPortInfo serialPortInfo;
    bool  ISInitialized;
//    short ISCurrentDirection;  // 0: unknown, -1: CCW, +1: CW
//    short ISCurrentStepPosition;
    short ISCurrentPort;
//    short ISPortStepPositions[5];  // 0: Eye1, 1: Color, 2: Spectro, 3: CCD, 4: Park
//    bool  FWInitialized;
//    short FWCurrentPosition;
    bool  SPIsLampOn;
    int   SPWavelength;

};

#endif // INSTRUMENTCONTROLLER_H
