#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QUdpSocket>
#include <QHostAddress>
#include <QMultiMap>
#include <QTimer>
#include "packetdata.h"

struct FileMetadata {
    uint datagramCount;
    QString fileName;
};

class Server : public QUdpSocket
{
    Q_OBJECT

public:
    explicit Server(QObject *parent = nullptr);

private:
    QHostAddress lastSenderAddress;
    quint16 lastSenderPort = 0;

    QMultiMap<qint64, PacketData> arrPackDatagram;
    QMap<qint64, FileMetadata> fileMetadataMap;
    QTimer *timer;

    bool sendAnswer(qint64 packId, uint datagramId);
    void assembleFile(qint64 packId);

private slots:
    void onReadyRead();
};

#endif // SERVER_H
