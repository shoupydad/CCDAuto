#ifndef ROBOFOCUSER_H
#define ROBOFOCUSER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>

#define MAX_ROBOFOCUSER_POSITION 9999
#define MIN_ROBOFOCUSER_POSITION 0
#define MAX_ROBOFOCUSER_TEMPERATURE 999999
#define MIN_ROBOFOCUSER_TEMPERATURE 0

class RoboFocuser : public QObject {

    Q_OBJECT

public:
    RoboFocuser();
    virtual ~RoboFocuser(void);

    int ErrMessageCount;
    bool Connect();
    bool Disconnect();
    bool isConnected();
    bool Grab();
    bool Release();
    bool SetUserButtonOnOff(short Button, bool On);  // true -> On
    bool GetUserButtonState(short Button);  // true -> On
    bool SendCommand(char *Command, char *Response, int wait_mSecs);
    void AddCheckSum(char *buffer);
    bool GetPosition(int *position);
    bool GoToPosition(int position);
    bool GetTemperature(double *Temperature);

private:

    bool serialPortFound;
    bool Available;
    QSerialPort *serialPortPtr;
    QSerialPortInfo serialPortInfo;

};

#endif // ROBOFOCUSER_H
