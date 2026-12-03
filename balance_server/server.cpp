#include "server.h"
#include <QDebug>

Server::Server(QObject *parent): QTcpServer(parent)
{
    address = QHostAddress::Any;
    
    if (!listen(address, port)) {
        qDebug() << "Failed to listen on port" << port;
    } else {
        qDebug() << "Server listening on port" << port;
    }
    
    connect(this, &Server::newConnection, this, &Server::processConnect);

    // Загружаем список других серверов
    QSettings settings(QString("server_list.ini"), QSettings::IniFormat, this);
    QStringList serversList = settings.value("servers").toStringList();
    QStringList portsList = settings.value("ports").toStringList();

    // Определяем свой адрес и порт
    QString myAddress = "127.0.0.1";
    quint16 myPort = port;

    for(int servIndex = 0; servIndex < serversList.size(); servIndex++)
    {
        // Пропускаем себя
        if (serversList[servIndex] == myAddress && 
            portsList[servIndex].toUInt() == myPort) {
            qDebug() << "Skipping self connection";
            continue;
        }
        
        QHostAddress address(serversList[servIndex]);
        Server_address *serv = new Server_address;
        serv->address = address;
        serv->port = portsList[servIndex].toUInt();
        serv->load = 50;
        servers.push_back(serv);
        
        qDebug() << "Added server:" << serversList[servIndex] << ":" << serv->port;
    }

    // Подключаемся к другим серверам
    for(const auto server : servers)
    {
        qDebug() << "Connecting to" << server->address.toString() << ":" << server->port;
        server->sock.connectToHost(server->address, server->port);
    }

    // Таймер для обмена нагрузкой
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, [=](){
        for(const auto server : servers)
        {
            if (server->sock.state() == QAbstractSocket::ConnectedState) {
                server->sock.write("LOAD");
                
                if(server->sock.bytesAvailable() > 0) {
                    QByteArray data = server->sock.readAll();
                    if(data.startsWith("LOAD:")) {
                        bool ok;
                        int load = QString(data).mid(5).toInt(&ok);
                        if(ok) {
                            server->load = load;
                            qDebug() << "Server" << server->address.toString() 
                                    << "load:" << load << "%";
                        }
                    }
                }
            }
        }
    });
    m_timer->start(1000);
}

void Server::processConnect()
{
    QTcpSocket* clientSocket = nextPendingConnection();
    
    qDebug() << "New client connected, my load:" << m_myLoad;

    Server_address* bestServer = nullptr;
    int minLoad = m_myLoad;

    // Ищем сервер с меньшей нагрузкой
    for (auto server : servers) {
        if(server->sock.state() == QAbstractSocket::ConnectedState) {
            if(server->load < minLoad) {
                minLoad = server->load;
                bestServer = server;
            }
        }
    }

    // Если нашли сервер с нагрузкой меньше на 10%
    if (bestServer && bestServer->load < m_myLoad - 10) {
        QString redirectServer = QString("%1:%2\n")
                                     .arg(bestServer->address.toString())
                                     .arg(bestServer->port);
        clientSocket->write(redirectServer.toUtf8());
        clientSocket->flush();
        clientSocket->disconnectFromHost();
        clientSocket->deleteLater();
        qDebug() << "Redirecting client to" << bestServer->address.toString();
    } else {
        qDebug() << "Serving client locally";
        new ProcessClient(clientSocket, this, this);
    }
}

void Server::updateLoad(int load) {
    m_myLoad = load;
    qDebug() << "My load updated to:" << load << "%";
}

int Server::getLoad() {
    return m_myLoad;
}