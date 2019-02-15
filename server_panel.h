#ifndef SERVER_PANEL_H
#define SERVER_PANEL_H

#include <QObject>
#include "httpserver/httprequesthandler.h"

class QTcpServer;
class QNetworkSession;
class Manager;


class RequestHandlerPanel : public HttpRequestHandler
{
    void service(HttpRequest& request, HttpResponse& response);

    bool serviceRequest( const QString& requestType, HttpRequest& request, HttpResponse& response );
    void respChannels(HttpResponse &response, int groupId);

    Manager* mManager;
public:
    RequestHandlerPanel( Manager* manager, QObject* parent = nullptr );

};


class ServerPanel : public QObject
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

public:
    ServerPanel(QObject *parent = nullptr);
    void listen(Manager* manager);
};

#endif // SERVER_H
