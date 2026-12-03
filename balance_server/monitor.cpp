#include "monitor.h"
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QDebug>

NetworkMonitor::NetworkMonitor(const QString &iface, QObject *parent)
    : QObject(parent), m_interface(iface) {

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &NetworkMonitor::checkNetworkLoad);
    m_timer->start(1000);

    qDebug() << "Monitoring incoming traffic on interface:" << m_interface;
}

void NetworkMonitor::checkNetworkLoad() {
    QFile file("/proc/net/dev");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Cannot open /proc/net/dev";
        return;
    }

    QTextStream in(&file);
    quint64 rxBytes = 0;
    bool found = false;

    in.readLine(); // пропускаем заголовок
    in.readLine(); // пропускаем заголовок

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        line.replace(':', ' ');
        QStringList parts = line.split(' ', Qt::SkipEmptyParts);

        if (parts.size() >= 10 && parts[0] == m_interface) {
            rxBytes = parts[1].toULongLong();
            found = true;
            break;
        }
    }
    file.close();

    if (!found) {
        qWarning() << "Interface" << m_interface << "not found";
        return;
    }

    if (m_prevRxBytes > 0) {
        quint64 rxSpeed = rxBytes - m_prevRxBytes;
        emit rxSpeedUpdated(rxSpeed);
    }

    m_prevRxBytes = rxBytes;
}