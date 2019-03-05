#ifndef SERVER_PANEL_H
#define SERVER_PANEL_H

#include <QObject>
#include "server_http.h"
#include "onetimeflag.h"

class QTcpServer;
class QNetworkSession;
class Manager;
class Compress;
class SitePanel;
class ServerPanel;
class ChannelManager;

class User : public UserHttp
{
public:
    enum struct Changed
    {
        ChannelStatus = 0,
        InputInfo = 1,
        Last
    };

    OneTimeFlags<Changed> mChanged;

private:

    void onRequest( RequestHttp &request, ResponseHttp &response );

    bool respAll( RequestHttp& request, ResponseHttp& response );
    bool respFile(const QString &path, RequestHttp &request, ResponseHttp &response);
    bool respChannels(const QString &cmd, RequestHttp &request, ResponseHttp &response, int id);
    bool respChannelsBtn(const QString &cmd, int channelId);
    bool respHeader(const QString &cmd, ResponseHttp &response );
    bool respClients(const QString& cmd,  ResponseHttp &response, int id );

    ServerPanel* mServer = nullptr;
    Manager* m();
    ChannelManager* cm();

public:
    User( ServerPanel* _server );
};


class SitePanel : public SiteHttp
{
    Compress* mCompress = nullptr;
    bool mIsUseCompessed = false;
public:
    SitePanel(const QString& dir);

    void init(bool useCompressed);

    QByteArray readFile(const QString& path, bool* isOk = nullptr);
};

class ServerPanel : public ServerHttp
{
    Q_OBJECT

    Manager* mManager = nullptr;
    SitePanel* mSite = nullptr;

public:
    ServerPanel(QObject *parent = nullptr);
    ~ServerPanel();

    Manager* manager(){ return mManager; };
    SitePanel* site(){ return mSite; }

    void listen(Manager* _manager);

    UserHttp* createNewUser();
};

#endif // SERVER_H
