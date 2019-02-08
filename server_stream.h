#ifndef SERVER_STREAM_H
#define SERVER_STREAM_H

#include <QObject>
#include "httpserver/httprequesthandler.h"

class QTcpServer;
class QNetworkSession;

class RequestHandlerStream : public HttpRequestHandler
{
    void service(HttpRequest& request, HttpResponse& response);

public:
    RequestHandlerStream( QObject* parent = nullptr);
};


class ServerStream : public QObject
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

public:
    ServerStream(QObject *parent = nullptr);
    void listen();

};

#endif // SERVER_STREAM_H
