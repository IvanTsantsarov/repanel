#ifndef CHANNEL_H
#define CHANNEL_H

#include <QJsonArray>
#include <QJsonObject>
#include <QVariant>
#include <QString>
#include <QList>
#include <QMap>
#include <QMutex>

class Settings;

class UnitId : public QObject
{
    Q_OBJECT

protected:

    static int gGlobalId;

    int mId = -1;
    QString mName;
    Settings* mSettings = nullptr;
public:
    UnitId(int _id, QString _name, Settings* _settings);
    UnitId(int _section, Settings* _settings);
    virtual ~UnitId(){}

    inline int id(){ return mId;}
    inline QString name(){ return mName;}
    inline bool isValid(){ return mId >= 0; }

    virtual void save(int _section);
    virtual void fromJson(QJsonObject& json);


    enum struct JsonMode
    {
        Refresh = 0,  // refresh (realtime)
        Page = 1,  // page (on opening page with statistics)
        Set = 2,  // settings (on opening settings page)
        Info = 3  // info (on terminal command)
    };

    virtual QJsonObject toJSon(JsonMode mode = JsonMode::Refresh);
    virtual QString info();
};

class ProcessStream;
class Client;

class Channel : public UnitId
{
    Q_OBJECT

    bool mIsEnabled = false;
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup = -1;

    ProcessStream* mStream = nullptr;
    ProcessStream* mStreamBk = nullptr; // back stream if mStream doesn't work
    void createStreams(int delay);

    typedef QList<Client*> ClientList;
    ClientList mClients;

    friend class ProcessTop;

    QString makeStreamCommand(bool isBackStream = false);

    int mMemPerc = 0, mCpuPerc = 0;

public:
    enum struct Status {
        NotRunning = 0,     // white
        Starting = 1,       // yellow br
        Running = 2,        // green
        StartingBk = 3,     // yellow
        RunningBk = 4,      // blue
        Error = 5           // red
    };
private:
    Status mStatus;
public:
    Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled);
    Channel(int _section, int _delay);

    ~Channel();

    void overwriteId(int newId){ mId = newId; }

    QString source(){ return mSource; }
    QString sourceBk(){ return mSourceBack; }
    inline int group(){ return mGroup; }
    int memPerc(){ return mMemPerc; }
    int cpuPerc(){ return mCpuPerc; }
    void save(int _section);

    QString path(){ return QString("/%1").arg(mId); }

    ProcessStream* stream(){ return mStream; }

    Client* addClient(Client* c);
    void removeClient(Client* c);

    ClientList clients(){ return mClients; }
    int clientsCount(){ return mClients.count(); }
    void sendStream(const QByteArray& data);

    void fromJSon(QJsonObject& json);
    QJsonObject toJSon(JsonMode mode = JsonMode::Refresh);

    void setEnabled(bool is);
    bool isEnabled(){ return mIsEnabled; }
    bool isOn();

    void update();

private slots:
    void onPrimaryNotStarting();
    void onPrimaryStop();
    void onPrimaryStart();

    void onSecondaryNotStarting();
    void onSecondaryStop();
    void onSecondaryStart();
};


class Group : public UnitId
{
    QList<int> mChannels;
public:
    Group(int _groupId, QString _name);
    Group(int _section);
    virtual ~Group(){}

    void add(int channelId);
    bool isInside(int channelId);
    void save(int _section);
    QList<int> channels(){ return mChannels; }

    inline int channelsCount() { return mChannels.count(); }
};

class QTcpSocket;

class ChannelManager
{
    typedef  QMap<int, Channel*> ChannelsMap;
    ChannelsMap mChannels;

    typedef  QMap<int, Group*> GroupMap;
    GroupMap mGroups;

    typedef  QMap<int, Client*> ClientMap;
    ClientMap mClients;

    QMutex mMutex;

public:
    void init();

    Channel* channel(int id){ return mChannels[id]; }
    Group* group(int id){ return mGroups[id]; }
    Client* client(int id){ return mClients[id];}

    Client* addClient(int channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    bool removeClient(int id);
    bool kickClient(int id);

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

    bool importM3u(const QString& path); // inputs
    QString exportM3u(); // outputs

    bool channelDelete(int id);
};

#endif // CHANNEL_H
