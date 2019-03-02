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

    bool includeFile(QByteArray &text, const QString& srcPath, int& level);

    void respWriteJson(HttpResponse& response, const QJsonObject& json);
    void respWriteData(HttpResponse& response, const QByteArray& data);

    bool serviceRequest( HttpRequest& request, HttpResponse& response );

    bool respFile(const QString &path, HttpRequest &request, HttpResponse &response);
    bool respChannels(const QString &cmd, HttpRequest &request, HttpResponse &response, int id);
    bool respChannelsBtn(const QString &cmd, int channelId);
    bool respHeader(const QString &cmd, HttpResponse &response );
    bool respClients(const QString& cmd,  HttpResponse &response, int id );


    QString decodeParam(HttpRequest &request, const QByteArray &name);

    bool mIsLoadFromDir = false;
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
