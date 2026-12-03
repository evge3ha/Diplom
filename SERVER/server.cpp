#include "server.h"
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QDataStream>
#include <QDateTime>

Server::Server(QObject *parent)
    : QUdpSocket(parent)
    , timer(new QTimer(this))
{
    quint16 port = 56047;

    qInfo() << "Текущая рабочая директория сервера:" << QDir::currentPath();

    if (!bind(QHostAddress::Any, port, BindFlag::ShareAddress | BindFlag::ReuseAddressHint)) {
        qFatal() << "Ошибка bind:" << errorString();
    }

    qInfo() << "UDP сервер запущен на порту" << port;

    connect(this, &QUdpSocket::readyRead, this, &Server::onReadyRead);

    // Настраиваем таймер для очистки старых пакетов
    timer->setInterval(60000);
    connect(timer, &QTimer::timeout, this, [this]() {
        qDebug() << "Таймер очистки: активных пакетов:" << arrPackDatagram.size();
    });
    timer->start();
}

void Server::onReadyRead()
{
    while (hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(pendingDatagramSize());
        QHostAddress senderAddress;
        quint16 senderPort;

        qint64 bytesRead = readDatagram(datagram.data(), datagram.size(), &senderAddress, &senderPort);

        if (bytesRead == -1) {
            qWarning() << "Ошибка чтения датаграммы:" << errorString();
            continue;
        }

        qDebug() << "Получено от" << senderAddress.toString() << ":" << senderPort
                 << "размер:" << bytesRead << "байт";

        // Парсим пакет
        PacketData pack = PacketData::fromByteArray(datagram);

        qDebug() << "Пакет ID:" << pack.packId << "Датаграмма №:" << pack.datagramNumber;

        if (pack.isTrue) {
            qInfo() << "Датаграмма целостная";

            // Сохраняем адрес отправителя для ответа
            lastSenderAddress = senderAddress;
            lastSenderPort = senderPort;

            // Отправляем подтверждение
            if (sendAnswer(pack.packId, pack.datagramNumber)) {
                qDebug() << "Подтверждение отправлено для датаграммы" << pack.datagramNumber;
            }

            if (pack.datagramNumber == 0) {
                // Системный пакет с метаданными
                QDataStream stream(pack.datagram);
                stream.setVersion(QDataStream::Qt_5_15);

                FileMetadata metadata;
                stream >> metadata.datagramCount;
                stream >> metadata.fileName;

                if (stream.status() != QDataStream::Ok) {
                    qWarning() << "Ошибка чтения метаданных из системного пакета";
                    continue;
                }

                fileMetadataMap.insert(pack.packId, metadata);
                qInfo() << "Получены метаданные для пакета" << pack.packId;
                qInfo() << "  Имя файла:" << metadata.fileName;
                qInfo() << "  Ожидается датаграмм:" << metadata.datagramCount;

            } else {
                // Обычный пакет с данными
                arrPackDatagram.insert(pack.packId, pack);

                uint receivedCount = arrPackDatagram.count(pack.packId);
                uint expectedCount = fileMetadataMap.value(pack.packId).datagramCount;

                qDebug() << "Получено" << receivedCount << "из" << expectedCount << "датаграмм";

                if (expectedCount > 0 && receivedCount >= expectedCount) {
                    qInfo() << "Все датаграммы получены для пакета" << pack.packId;
                    assembleFile(pack.packId);
                }
            }
        } else {
            qWarning() << "Датаграмма повреждена или хэш не совпадает";
        }
    }
}

bool Server::sendAnswer(qint64 packId, uint datagramId)
{
    if (state() != QAbstractSocket::BoundState) {
        qWarning() << "Сокет не привязан, состояние:" << state();
        return false;
    }

    if (!lastSenderAddress.isNull() && lastSenderPort > 0) {
        QByteArray ackData;
        QDataStream stream(&ackData, QIODevice::WriteOnly);
        stream.setVersion(QDataStream::Qt_5_15);
        stream << packId << datagramId;

        qint64 bytesWritten = writeDatagram(ackData, lastSenderAddress, lastSenderPort);

        if (bytesWritten == -1) {
            qCritical() << "Ошибка отправки подтверждения:" << errorString();
            return false;
        }

        return true;
    }

    qWarning() << "Адрес отправителя не установлен";
    return false;
}

void Server::assembleFile(qint64 packId)
{
    auto range = arrPackDatagram.equal_range(packId);

    // Проверяем, есть ли данные
    if (range.first == range.second) {
        qWarning() << "Нет данных для сборки файла с ID:" << packId;
        return;
    }

    // Получаем метаданные файла
    FileMetadata metadata = fileMetadataMap.value(packId);
    QString originalFileName = metadata.fileName;

    // Если имя файла пустое, используем ID
    if (originalFileName.isEmpty()) {
        originalFileName = QString("file_%1").arg(packId);
    }

    qInfo() << "=== НАЧАЛО СБОРКИ ФАЙЛА ===";
    qInfo() << "Пакет ID:" << packId;
    qInfo() << "Имя файла:" << originalFileName;
    qInfo() << "Найдено датаграмм:" << arrPackDatagram.count(packId);
    qInfo() << "Ожидалось датаграмм:" << metadata.datagramCount;

    // Создаем директорию для сохранения файлов
    QDir dir;
    QString receiveDir = "received_files";

    if (!dir.exists(receiveDir)) {
        if (dir.mkdir(receiveDir)) {
            qInfo() << "Директория создана:" << QDir(receiveDir).absolutePath();
        } else {
            qWarning() << "Не удалось создать директорию:" << receiveDir;
            receiveDir = ".";
        }
    }

    // Генерируем уникальное имя файла (чтобы не перезаписывать существующие)
    QString baseName = QFileInfo(originalFileName).completeBaseName();
    QString extension = QFileInfo(originalFileName).suffix();
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");

    QString finalFileName;
    if (!extension.isEmpty()) {
        finalFileName = QString("%1_%2.%3").arg(baseName).arg(timestamp).arg(extension);
    } else {
        finalFileName = QString("%1_%2").arg(baseName).arg(timestamp);
    }

    QString filePath = QString("%1/%2").arg(receiveDir).arg(finalFileName);
    QString absolutePath = QDir::current().absoluteFilePath(filePath);

    qInfo() << "Сохранение файла по пути:" << absolutePath;

    QFile file(absolutePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qCritical() << "Не удалось создать файл:" << absolutePath;
        qCritical() << "Ошибка:" << file.errorString();
        return;
    }

    // Сортируем датаграммы по номеру
    QMap<uint, QByteArray> sortedData;
    qInfo() << "Сортировка датаграмм...";

    for (auto it = range.first; it != range.second; ++it) {
        uint datagramNum = it.value().datagramNumber;
        if (datagramNum > 0) { // Игнорируем системный пакет (номер 0)
            sortedData.insert(datagramNum, it.value().datagram);
            qDebug() << "  Датаграмма" << datagramNum << "размер" << it.value().datagram.size() << "байт";
        }
    }

    if (sortedData.isEmpty()) {
        qWarning() << "Нет данных для сохранения (только системные пакеты)";
        file.close();
        return;
    }

    qInfo() << "Запись" << sortedData.size() << "датаграмм в файл...";

    // Записываем данные в правильном порядке
    qint64 totalSize = 0;
    bool writeError = false;

    for (auto it = sortedData.begin(); it != sortedData.end(); ++it) {
        qint64 written = file.write(it.value());
        if (written != it.value().size()) {
            qWarning() << "Ошибка записи датаграммы" << it.key()
                       << ": записано" << written << "из" << it.value().size() << "байт";
            writeError = true;
        }
        totalSize += written;
    }

    file.close();

    if (writeError) {
        qWarning() << "При записи файла возникли ошибки";
    } else {
        qInfo() << "Файл успешно сохранен!";
    }

    qInfo() << "Путь к файлу:" << absolutePath;
    qInfo() << "Общий размер:" << totalSize << "байт";
    qInfo() << "Количество датаграмм:" << sortedData.size();
    qInfo() << "Исходное имя файла:" << originalFileName;
    qInfo() << "Сохраненное имя:" << finalFileName;
    qInfo() << "=== ЗАВЕРШЕНИЕ СБОРКИ ФАЙЛА ===";

    // Проверяем размер файла
    QFileInfo fileInfo(absolutePath);
    if (fileInfo.exists()) {
        qInfo() << "Проверка файла: существует, размер:" << fileInfo.size() << "байт";
        if (fileInfo.size() == 0) {
            qWarning() << "ВНИМАНИЕ: Файл пустой!";
        }
    } else {
        qWarning() << "Файл не был создан!";
    }

    // Очищаем данные по этому пакету
    arrPackDatagram.remove(packId);
    fileMetadataMap.remove(packId);
}
