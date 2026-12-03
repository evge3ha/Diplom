#include "packetdata.h"
#include <QCryptographicHash>
#include <QDebug>
#include <QIODevice>

PacketData::PacketData(QObject *parent)
    : QObject(parent)
    , packId(0)
    , datagramNumber(0)
    , isTrue(false)
{
}

PacketData::PacketData(qint64 packId, uint datagramNumber, const QByteArray &datagram, QObject *parent)
    : QObject(parent)
    , packId(packId)
    , datagramNumber(datagramNumber)
    , datagram(datagram)
    , isTrue(false)
{
}

PacketData::~PacketData()
{
    if (timer.isActive()) {
        timer.stop();
    }
}

QByteArray PacketData::toByteArray() const
{
    QByteArray tmp;
    QDataStream tmpStr(&tmp, QIODevice::WriteOnly);
    tmpStr.setVersion(QDataStream::Qt_5_15);

    // Записываем основные данные
    tmpStr << packId << datagramNumber << datagram;

    // Вычисляем хэш от записанных данных
    QCryptographicHash hashCalculator(QCryptographicHash::Sha3_256);
    hashCalculator.addData(tmp);
    QByteArray hashValue = hashCalculator.result();

    // Добавляем хэш
    tmpStr << hashValue;

    return tmp;
}
