#ifndef FOCUSER_H
#define FOCUSER_H

#include <QObject>

//#include "zwoeaf.h"
//#include "robofocuser.h"

class Focuser : public QObject
{
    Q_OBJECT
public:
    explicit Focuser(QObject *parent = nullptr);

    bool Connect();
    bool Disconnect();
    bool GetTemperature(double *temperature);
    bool GetPosition(int *position);
    bool isMoving();
    bool MoveRel(int numSteps);
    bool MoveAbs(int position);
    bool Sync(int newPosValue);
    bool Stop();
    bool Grab(bool wait);
    bool Release();
    bool isConnected();

private:

//    RoboFocuser *roboFocuser;
//    ZwoEAF *zwoEAFFocuser;

    double curTemp;
    int curPosition;
    int backlash;
    bool Connected;

signals:

};

#endif // FOCUSER_H
