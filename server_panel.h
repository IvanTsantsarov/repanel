#ifndef SERVER_PANEL_H
#define SERVER_PANEL_H

#include <QObject>
#include "server_http.h"

class QTcpServer;
class QNetworkSession;
class Manager;


class ConnectionPanel : public ConnectionHandlerHttp
{
    void onRequest( RequestHttp& , ResponseHttp& );

    bool includeFile(QByteArray &text, const QString& srcPath, int& level);

    void respWriteJson(ResponseHttp& response, const QJsonObject& json);
    void respWriteData(ResponseHttp& response, const QByteArray& data);

    bool serviceRequest( RequestHttp& request, ResponseHttp& response );

    bool respFile(const QString &path, RequestHttp &request, ResponseHttp &response);
    bool respChannels(const QString &cmd, RequestHttp &request, ResponseHttp &response, int id);
    bool respChannelsBtn(const QString &cmd, int channelId);
    bool respHeader(const QString &cmd, ResponseHttp &response );
    bool respClients(const QString& cmd,  ResponseHttp &response, int id );

    // QString decodeParam(RequestHttp &request, const QByteArray &name);

    bool mIsLoadFromDir = false;
    Manager* mManager;
public:
    ConnectionPanel( Manager* manager, QObject* parent = nullptr );

};


class ServerPanel : public ServerHttp
{
    Q_OBJECT

    QNetworkSession *mSession = nullptr;
    // RequestHandler* mRequestHandler = nullptr;

public:
    ServerPanel(QObject *parent = nullptr);
    void listen(Manager* manager);
};

#endif // SERVER_H
