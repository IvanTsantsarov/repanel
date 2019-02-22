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

    bool serviceRequest( HttpRequest& request, HttpResponse& response );
    bool respChannels(const QString &cmd, HttpResponse &response, int groupId);
    bool respChannelsBtn(const QString &cmd, int channelId);
    bool respFile(const QString &path, HttpResponse &response);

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
