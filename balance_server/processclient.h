#ifndef PROCESSCLIENT_H
#define PROCESSCLIENT_H

#include <QObject>
#include <QTcpSocket>

class Server; // forward declaration

class ProcessClient : public QObject
{
    Q_OBJECT
public:
    explicit ProcessClient(QTcpSocket *soc, Server *server, QObject *parent = nullptr);

private slots:
    void readyRead();

private:
    Server *m_server;
};

#endif // PROCESSCLIENT_H