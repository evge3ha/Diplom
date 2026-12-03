#include "processclient.h"
#include "server.h"
#include <QDebug>

ProcessClient::ProcessClient(QTcpSocket *soc, Server *server, QObject *parent)
    : QObject{parent}
    , m_server(server)
{
    connect(soc, &QTcpSocket::readyRead, this, &ProcessClient::readyRead);
    connect(soc, &QTcpSocket::disconnected, this, &ProcessClient::deleteLater);
}

void ProcessClient::readyRead()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if(!socket) return;

    QByteArray data = socket->readAll();
    qDebug() << "ProcessClient received:" << data;

    if (data.startsWith("LOAD")) {
        int load = m_server->getLoad();
        QString response = QString("LOAD:%1\n").arg(load);
        socket->write(response.toUtf8());
        qDebug() << "Sent load response:" << response.trimmed();
    }
}