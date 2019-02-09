#ifndef SERVER_STREAM_H
#define SERVER_STREAM_H

#include <QObject>
#include "httpserver/httprequesthandler.h"

class QTcpServer;
class QNetworkSession;
class ChannelManager;

class RequestHandlerStream : public HttpRequestHandler
{
    ChannelManager* mChannelManager = nullptr;
    void service(HttpRequest& request, HttpResponse& response);

public:
    RequestHandlerStream( ChannelManager* manager, QObject* parent = nullptr);
};




class ServerStream : public QObject
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

    ChannelManager* mChannelManager = nullptr;

public:
    ServerStream(ChannelManager* manager, QObject *parent = nullptr);
    void listen();

};

#endif // SERVER_STREAM_H
