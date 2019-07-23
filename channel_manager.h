#ifndef CHANNEL_MANAGER_H
#define CHANNEL_MANAGER_H

#include <QObject>
#include <QMap>
#include <QMutex>
#include <QJsonArray>
#include <QTimer>


class QTcpSocket;

class Channel;
class Group;
class Client;
class SocketReader;

class ChannelManager : public QObject
{
    Q_OBJECT
    typedef  QMap<int, Channel*> ChannelsMap;
    ChannelsMap mChannels;

    typedef  QMap<int, Group*> GroupMap;
    GroupMap mGroups;

    typedef  QMap<int, Client*> ClientMap;
    ClientMap mClients;


    QMap<QString, int> mBlockedIp;// ip string, logins attempts

    QMutex mMutex;

    void removeClient(Client *cl);

    enum struct Action
    {
        Enable = 0,
        Disable,
        Set,
        Delete,

        // no pointer to channel
        New,
        EnableAll,
        DisableAll
    };

    struct ChannelReq {
        Action action;
        int id;
        QString name, source, sourceBack, cmd;
        int group;
        bool isEnabled;
    };

    QList<ChannelReq*> mChannelsRequest;

    void manipulateChannelsRequest(bool isClear, ChannelReq* req = nullptr);

    void disableChannelInternal(Channel* ch);

    bool saveGroups();

    bool mIsReloadChannels = false;
    void reloadChanels();

    QString mRestreamerPath;

    bool mIsSaveAllowed = true;
    bool mIsRegistered = false;

public:
    ~ChannelManager();
    void init(bool isRegistered);

    Channel* channel(int id){ return mChannels.value(id); }
    Group* group(int id){ return mGroups.value(id); }
    Client* client(int id){ return mClients.value(id); }

    int newChannel(QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled);
    void setChannel(int id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group );
    bool deleteChannel(int id);

    void enableChannel(int id, bool is);
    void enableChannels(int groupId, bool is);

    Client* addClient(int channelId, const QString& _ip, const QString& _agent, SocketReader* _socketReader);

    bool kickClient(int id);
    bool blockClient(int id);

    int channelsCount(){ return mChannels.count(); }
    int clientsCount(){ return mClients.count(); }

    void save();

    // Only for imediate use!!!

    // if groupId ==-1 - list all channels/groups
    typedef QList<Channel*> ChannelList;
    ChannelList channelsFromGroup(int groupId = -1);

    typedef QList<Group*> GroupList;
    GroupList groups();

    typedef QList<Client*> ClientList;
    ClientList clients(int channelId = -1);
    ////////////////////////////////////////

    QJsonArray channelsToJSon(int groupId = -1);
    QJsonArray clientsToJSon();
    QJsonArray groupsToJSon();

    bool importM3u(const QString& listStr, int group = -1, bool isOverwrite = false, bool isCopyBk = false); // inputs
    bool importM3uFile(const QString& path, int group = -1, bool isOverwrite = false, bool isCopyBk = false); // inputs
    QString exportM3u(int groupId, bool isRealId = false, bool isOutput = true); // outputs
    QStringList exportOutputs(int groupId = -1);
    bool exportOutputsFile(const QString& path, int groupId = -1);



    void update();

    int calculateStartDelay(const Channel *fromChannel);

    Group *newGroup(const QString& name);
    bool deleteGroup(int id);
    bool setGroup(int id, const QString& name);

    QString restreamePath(){ return mRestreamerPath; }
};


#endif // CHANNEL_MANAGER_H
