#ifndef SERVER_H
#define SERVER_H

#include <QObject>

class QTcpServer;
class QNetworkSession;

class Server : public QObject
{
    Q_OBJECT

    QTcpServer *mServer = nullptr;
    QNetworkSession *mSession = nullptr;

public:
    Server();
    void listen();
};

#endif // SERVER_H
