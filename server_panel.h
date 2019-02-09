#ifndef SERVER_PANEL_H
#define SERVER_PANEL_H

#include <QObject>
#include "httpserver/httprequesthandler.h"

class QTcpServer;
class QNetworkSession;

class RequestHandlerPanel : public HttpRequestHandler
{
    void service(HttpRequest& request, HttpResponse& response);

public:
    RequestHandlerPanel( QObject* parent = nullptr);
};


class ServerPanel : public QObject
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

public:
    ServerPanel(QObject *parent = nullptr);
    void listen();
};

#endif // SERVER_H
