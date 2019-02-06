#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include "httpserver/httprequesthandler.h"

class QTcpServer;
class QNetworkSession;

class RequestHandler : public HttpRequestHandler
{
    void service(HttpRequest& request, HttpResponse& response);

public:
    RequestHandler( QObject* parent = nullptr);
};

class Server : public QObject
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

public:
    Server(QObject *parent = nullptr);
    void listen();
};

#endif // SERVER_H
