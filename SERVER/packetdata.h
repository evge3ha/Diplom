#ifndef PACKETDATA_H
#define PACKETDATA_H

#include <QByteArray>
#include <QDataStream>

typedef unsigned int uint;

class PacketData
{
public:
    PacketData();
    PacketData(qint64 packId, uint datagramNumber, const QByteArray &datagram);

    QByteArray toByteArray() const;
    static PacketData fromByteArray(const QByteArray &arrIn);

    qint64 packId;
    uint datagramNumber;
    QByteArray datagram;
    QByteArray hash;
    bool isTrue;

private:
    static QByteArray genHash(const QByteArray &pack);
};

#endif // PACKETDATA_H
