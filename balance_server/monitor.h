#ifndef NETWORKMONITOR_H
#define NETWORKMONITOR_H

#include <QObject>
#include <QTimer>
#include <QString>

class NetworkMonitor : public QObject {
    Q_OBJECT

public:
    explicit NetworkMonitor(const QString &iface = "eth0", QObject *parent = nullptr);
    static const quint64 fullSpeed = 115343360;  // 110 Мбит/с в байтах

signals:
    void rxSpeedUpdated(quint64 bytesPerSec);

private slots:
    void checkNetworkLoad();

private:
    QString m_interface;
    quint64 m_prevRxBytes = 0;
    QTimer *m_timer = nullptr;
};

#endif // NETWORKMONITOR_H