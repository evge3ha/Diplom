#ifndef SERVER_H
#define SERVER_H

#include <QHostAddress>
#include <QTcpServer>
#include <vector>
#include <QSettings>
#include <QTimer>
#include "processclient.h"

class Server : public QTcpServer
{
    Q_OBJECT
public:
    Server(QObject *parent = nullptr);
    void updateLoad(int load);
    int getLoad();

private slots:
    void processConnect();

private:
    uint port = 58234;
    QHostAddress address;
    QTimer *m_timer{};
    int m_myLoad = 0;

    struct Server_address{
        QTcpSocket sock;
        QHostAddress address;
        uint port{};
        int load = 50;
    };

    std::vector<Server_address*> servers{};
};

#endif // SERVER_H