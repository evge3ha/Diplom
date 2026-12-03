#ifndef PROCESSFILE_H
#define PROCESSFILE_H

#include <QObject>
#include <QFile>
#include <QMultiMap>
#include "network.h"
#include "packetdata.h"

class ProcessFile : public QObject
{
    Q_OBJECT

public:
    explicit ProcessFile(QObject *parent = nullptr);

public slots:
    void processFile(const QString &path);
    void processAnswer(QByteArray answer);

private:
    Network *network;
    QMultiMap<qint64, PacketData*> arrPackDatagram;

    qint64 getRandomValue();
};

#endif // PROCESSFILE_H
