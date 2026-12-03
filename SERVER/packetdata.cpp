#include "packetdata.h"
#include <QCryptographicHash>
#include <QDebug>
#include <QIODevice>

PacketData::PacketData()
    : packId(0)
    , datagramNumber(0)
    , isTrue(false)
{
}

PacketData::PacketData(qint64 packId, uint datagramNumber, const QByteArray &datagram)
    : packId(packId)
    , datagramNumber(datagramNumber)
    , datagram(datagram)
    , isTrue(false)
{
}

QByteArray PacketData::toByteArray() const
{
    QByteArray tmp;
    QDataStream tmpStr(&tmp, QIODevice::WriteOnly);
    tmpStr.setVersion(QDataStream::Qt_5_15);

    // Записываем данные
    tmpStr << packId << datagramNumber << datagram;

    // Вычисляем хэш от записанных данных
    QByteArray hashValue = genHash(tmp);

    // Добавляем хэш
    tmpStr << hashValue;

    return tmp;
}

PacketData PacketData::fromByteArray(const QByteArray &arrIn)
{
    PacketData pack;

    QDataStream strIn(arrIn);
    strIn.setVersion(QDataStream::Qt_5_15);

    // Создаем временный буфер для чтения данных
    qint64 packId;
    uint datagramNumber;
    QByteArray datagram;
    QByteArray receivedHash;

    // Читаем данные
    strIn >> packId >> datagramNumber >> datagram >> receivedHash;

    if (strIn.status() != QDataStream::Ok) {
        qWarning() << "Ошибка чтения данных из пакета";
        return pack;
    }

    // Заполняем структуру
    pack.packId = packId;
    pack.datagramNumber = datagramNumber;
    pack.datagram = datagram;
    pack.hash = receivedHash;

    // Проверяем целостность данных
    // Создаем данные для проверки хэша
    QByteArray dataForHash;
    QDataStream verifyStream(&dataForHash, QIODevice::WriteOnly);
    verifyStream.setVersion(QDataStream::Qt_5_15);
    verifyStream << packId << datagramNumber << datagram;

    // Вычисляем хэш
    QCryptographicHash hashCalculator(QCryptographicHash::Sha3_256);
    hashCalculator.addData(dataForHash);
    QByteArray calculatedHash = hashCalculator.result();

    // Сравниваем хэши
    pack.isTrue = (calculatedHash == receivedHash);

    qDebug() << "Проверка целостности:" << (pack.isTrue ? "OK" : "FAILED");

    return pack;
}

QByteArray PacketData::genHash(const QByteArray &pack)
{
    QCryptographicHash hash(QCryptographicHash::Sha3_256);
    hash.addData(pack);
    return hash.result();
}
