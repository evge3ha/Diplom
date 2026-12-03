#ifndef NETWORK_H
#define NETWORK_H

#include <QUdpSocket>
#include <QHostAddress>

class Network : public QUdpSocket
{
    Q_OBJECT

public:
    explicit Network(QObject *parent = nullptr);
    void sendPack(const QByteArray &pack);

signals:
    void ACK_Datagramm(QByteArray answer);

private slots:
    void onReadyRead();

private:
    int port;
    QHostAddress address;
};

#endif // NETWORK_H
