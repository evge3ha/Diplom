#include "processfile.h"
#include <iostream>
#include <QDataStream>
#include <QDateTime>
#include <random>
#include <QTimer>
#include <QDebug>
#include <QFileInfo>
#include <QThread>

ProcessFile::ProcessFile(QObject *parent) : QObject(parent)
{
    network = new Network(this);
    qInfo() << "Сеть инициализирована";
    connect(network, &Network::ACK_Datagramm, this, &ProcessFile::processAnswer);
}

void ProcessFile::processFile(const QString &path)
{
    qInfo() << "Начало обработки файла:" << path;

    QFileInfo fileInfo(path);
    if (!fileInfo.exists()) {
        qWarning() << "Файл не существует:" << path;
        return;
    }

    if (!fileInfo.isFile()) {
        qWarning() << "Путь не является файлом:" << path;
        return;
    }

    if (!fileInfo.isReadable()) {
        qWarning() << "Файл недоступен для чтения:" << path;
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Не удалось открыть файл:" << path;
        qWarning() << "Ошибка:" << file.errorString();
        return;
    }

    qInfo() << "Файл открыт, размер:" << file.size() << "байт";

    // Сначала читаем все данные
    QList<QByteArray> allData;
    qint64 totalBytes = 0;

    while (!file.atEnd()) {
        QByteArray data = file.read(1400);
        if (!data.isEmpty()) {
            allData.append(data);
            totalBytes += data.size();
        }
    }

    file.close();

    uint datagramCounter = allData.size();
    if (datagramCounter == 0) {
        qWarning() << "Файл пустой или не содержит данных:" << path;
        return;
    }

    qint64 packNum = getRandomValue();
    QString fileName = fileInfo.fileName(); // Получаем имя файла с расширением
    qInfo() << "Создание пакетов. ID:" << packNum << "Количество датаграмм:" << datagramCounter
            << "Имя файла:" << fileName;

    // Создаем пакеты данных
    for (uint i = 0; i < datagramCounter; i++) {
        PacketData *pack = new PacketData(packNum, i + 1, allData[i], this);
        arrPackDatagram.insert(packNum, pack);
        qDebug() << "Создана датаграмма" << (i + 1) << "размером" << allData[i].size() << "байт";
    }

    // Создаем системный пакет с метаданными
    QByteArray metaData;
    QDataStream metaStream(&metaData, QIODevice::WriteOnly);
    metaStream.setVersion(QDataStream::Qt_5_15);

    // Отправляем количество датаграмм и имя файла
    metaStream << datagramCounter;
    metaStream << fileName;

    PacketData *sysPack = new PacketData(packNum, 0, metaData, this);
    QByteArray sysPackData = sysPack->toByteArray();

    qInfo() << "Отправка системного пакета с метаданными";
    qInfo() << "  Количество датаграмм:" << datagramCounter;
    qInfo() << "  Имя файла:" << fileName;

    network->sendPack(sysPackData);

    // Отправляем все датаграммы файла
    auto range = arrPackDatagram.equal_range(packNum);
    int sentCount = 0;

    for(auto it = range.first; it != range.second; ++it) {
        PacketData* packet = it.value();
        QByteArray packetData = packet->toByteArray();

        // Отправляем пакет
        network->sendPack(packetData);
        sentCount++;

        // Настраиваем таймер для повторной отправки при необходимости
        QTimer &timer = packet->getTimer();
        // Используем лямбда с захватом по значению
        connect(&timer, &QTimer::timeout, this, [this, packetData]() {
            qDebug() << "Таймаут: повторная отправка пакета";
            network->sendPack(packetData);
        });

        // Запускаем таймер с задержкой 2000 мс
        timer.start(2000);

        qDebug() << "Отправлена датаграмма" << packet->datagramNumber;

        // Небольшая задержка между отправкой пакетов (5 мс)
        QThread::msleep(5);
    }

    qInfo() << "Всего отправлено датаграмм:" << sentCount;
    qInfo() << "Общий объем данных:" << totalBytes << "байт";
}

void ProcessFile::processAnswer(QByteArray answer)
{
    if (answer.isEmpty()) {
        qWarning() << "Получен пустой ответ";
        return;
    }

    qint64 packId = 0;
    uint datagramId = 0;

    QDataStream strIn(&answer, QIODevice::ReadOnly);
    strIn.setVersion(QDataStream::Qt_5_15);

    strIn >> packId >> datagramId;

    qInfo() << "Получено подтверждение датаграммы" << datagramId << "пакета" << packId;

    // Удаляем подтвержденный пакет
    auto range = arrPackDatagram.equal_range(packId);
    bool found = false;

    for(auto it = range.first; it != range.second;) {
        if(it.value()->datagramNumber == datagramId) {
            found = true;
            // Останавливаем таймер перед удалением
            it.value()->getTimer().stop();
            delete it.value();  // Освобождаем память
            it = arrPackDatagram.erase(it);
            qInfo() << "Пакет" << datagramId << "удален, таймер остановлен";

            // Проверяем, все ли пакеты подтверждены
            if (!arrPackDatagram.contains(packId)) {
                qInfo() << "ВСЕ пакеты с ID" << packId << "успешно подтверждены!";
            }
        } else {
            ++it;
        }
    }

    if (!found) {
        qWarning() << "Пакет" << datagramId << "не найден в списке (возможно уже удален)";
    }
}

qint64 ProcessFile::getRandomValue()
{
    qint64 now = QDateTime::currentSecsSinceEpoch();
    std::mt19937_64 rng(static_cast<uint64_t>(now));
    std::uniform_int_distribution<qint64> dist(1, 1'000'000'000'000);
    qint64 randomValue = dist(rng);
    return randomValue;
}
