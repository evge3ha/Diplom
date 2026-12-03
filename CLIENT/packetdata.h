#ifndef PACKETDATA_H
#define PACKETDATA_H

#include <QByteArray>
#include <QDataStream>
#include <QTimer>
#include <QObject>

typedef unsigned int uint;

class PacketData : public QObject
{
    Q_OBJECT

public:
    explicit PacketData(QObject *parent = nullptr);
    PacketData(qint64 packId, uint datagramNumber, const QByteArray &datagram, QObject *parent = nullptr);
    ~PacketData();

    QByteArray toByteArray() const;

    qint64 packId;
    uint datagramNumber;
    QByteArray datagram;
    QByteArray hash;
    bool isTrue;

    QTimer& getTimer() { return timer; }

private:
    QTimer timer;
};

#endif // PACKETDATA_H
