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


class SitePanel : public SiteHttp
{
    Compress* mCompress = nullptr;
    bool mIsUseCompessed = false;
public:
    SitePanel(const QString& dir, bool isSendCompressed);
    ~SitePanel();

    bool init(bool useCompressed);

    QByteArray readFile(const QString& path, bool* isOk = nullptr);
    bool dumpFAT(const QString& destDir);
    bool loadFAT(const QString& srcDir, const QString& fatFile);
};

class ServerPanel : public ServerHttp
{
    Q_OBJECT

    Manager* mManager = nullptr;
    SitePanel* mSite = nullptr;

public:
    ServerPanel(QObject *parent = nullptr);
    ~ServerPanel();

    bool init();

    Manager* manager(){ return mManager; };
    SitePanel* site(){ return mSite; }

    bool listen(Manager* _manager, const QString &defaultIP);

    UserHttp* createNewUser(const SessionHttp& _session);
};

#endif // SERVER_H
