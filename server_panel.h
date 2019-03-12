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
    SitePanel(const QString& dir);
    ~SitePanel();

    bool init(bool useCompressed);

    QByteArray readFile(const QString& path, bool* isOk = nullptr);
};

class ServerPanel : public ServerHttp
{
    Q_OBJECT

    Manager* mManager = nullptr;
    SitePanel* mSite = nullptr;

    // QMap<QString> mBlacklist;

public:
    ServerPanel(QObject *parent = nullptr);
    ~ServerPanel();

    bool init();

    Manager* manager(){ return mManager; };
    SitePanel* site(){ return mSite; }

    bool listen(Manager* _manager);

    UserHttp* createNewUser(const QByteArray& _uuid = QByteArray());
};

#endif // SERVER_H
