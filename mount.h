#ifndef MOUNT_H
#define MOUNT_H

#include <QObject>
#include <QtNetwork>
#include <QAbstractSocket>


class Mount : public QObject
{
    Q_OBJECT
public:
    explicit Mount(QObject *parent = nullptr);

    bool Connect();
    bool Disconnect();
    bool getRADEC(double *RA, double *DEC);
    bool Bump(double raBumpArcsec, double decBumpArcsec);
    bool SlewTo(double RA, double DEC);
    bool FindHome();
    bool Park();
    bool UnPark();
    bool IsConnected();
    bool IsMountSlewing();
    bool IsOTAWest();

private:

    QTcpSocket tsxSocket; // TCP socket to TheSkyX TCP server
    bool connectedToTSXServer;
    bool connectedToIndiDriver;
    bool MountSlewing;
    bool OTAWest;

signals:

public slots:

    void gotConnected();
    void displayError();
};

#endif // MOUNT_H
