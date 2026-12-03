#include <QCoreApplication>
#include <QDebug>

#include "monitor.h"
#include "server.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    NetworkMonitor monitor("enp39s0");
    Server serv;

    QObject::connect(&monitor, &NetworkMonitor::rxSpeedUpdated,
                     [&serv](quint64 bytesPerSec) {
        int loadPercent = (bytesPerSec * 100) / NetworkMonitor::fullSpeed;
        serv.updateLoad(loadPercent);
        qInfo() << "My load:" << loadPercent << "%";
    });

    return app.exec();
}