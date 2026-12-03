#include "network.h"
#include <QDebug>

Network::Network(QObject *parent) : QUdpSocket(parent)
{
    port = 56047;
    address = QHostAddress("127.0.0.1");

    // Привязываемся к случайному порту для получения ответов
    if (!bind(QHostAddress::Any, 0, BindFlag::ShareAddress | BindFlag::ReuseAddressHint)) {
        qWarning() << "Не удалось привязать клиентский сокет:" << errorString();
    } else {
        qInfo() << "Клиентский сокет привязан к порту:" << localPort();
    }

    connect(this, &QUdpSocket::readyRead, this, &Network::onReadyRead);

    qInfo() << "Клиент настроен на отправку по адресу:" << address.toString() << "порт:" << port;
}

void Network::sendPack(const QByteArray &pack)
{
    if (state() != QAbstractSocket::BoundState) {
        qWarning() << "Сокет не готов к отправке, состояние:" << state();
        return;
    }

    qint64 bytesWritten = writeDatagram(pack, address, port);
    if (bytesWritten == -1) {
        qWarning() << "Ошибка отправки пакета:" << errorString();
    } else {
        qDebug() << "Отправлено байт:" << bytesWritten << "на" << address.toString() << ":" << port;
    }
}

void Network::onReadyRead()
{
    while (hasPendingDatagrams()) {
        QByteArray buf;
        buf.resize(pendingDatagramSize());
        QHostAddress senderAddress;
        quint16 senderPort;

        qint64 bytesRead = readDatagram(buf.data(), buf.size(), &senderAddress, &senderPort);
        if (bytesRead > 0) {
            qInfo() << "Получено подтверждение от" << senderAddress.toString() << ":" << senderPort
                    << "размер:" << bytesRead << "байт";
            emit ACK_Datagramm(buf);
        }
    }
}
