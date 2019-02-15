#ifndef CHANNEL_H
#define CHANNEL_H

#include <QJsonObject>

#include <QTextStream>
#include <QVariant>
#include <QString>
#include <QList>
#include <QMap>

class Settings;

class UnitId
{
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
    virtual void toJSon(QTextStream &ts);
};

class ProcessStream;
class Client;

class Channel : public UnitId
{
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup = -1;

    ProcessStream* mStream = nullptr;

    QList<Client*> mClients;

    friend class ProcessTop;

    int mMemPerc = 0, mCpuPerc = 0;

public:
    Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool isEnabled);
    Channel(int _section, int delay);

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

    int clientsCount(){ return mClients.count(); }
    void sendStream(const QByteArray& data);

    void fromJSon(QJsonObject& json);
    void toJSon(QTextStream &ts);
    QString info();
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
    void toJSon(QTextStream& ts);
    QString info();
};

class QTcpSocket;

class ChannelManager
{
    QMap<int, Channel*> mChannels;
    QMap<int, Group*> mGroups;
    QMap<int, Client*> mClients;

public:
    void init();

    Channel* channel(int id){ return mChannels[id]; }
    Group* group(int id){ return mGroups[id]; }
    Client* client(int id){ return mClients[id];}

    Client* addClient(int channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    bool removeClient(int id);

    // Only for imediate use!!!
    // if groupId ==-1 - list all channels
    QList<Channel*> channelsFromGroup(int groupId = -1);

    void channelsToJSon(QTextStream& ts, int groupId = -1);
    void clientsToJSon(QTextStream& ts);
    void groupsToJSon(QTextStream& ts);
};

#endif // CHANNEL_H
