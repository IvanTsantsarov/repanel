#ifndef CHANNEL_H
#define CHANNEL_H

#include <QTextStream>
#include <QVariant>
#include <QString>
#include <QList>
#include <QMap>

class Settings;

class UnitId
{
protected:
    int mId = -1;
    QString mName;
    Settings* mSettings = nullptr;
public:
    UnitId(int _id, QString _name, Settings* _settings);
    UnitId(int _section, Settings* _settings);
    virtual ~UnitId(){}

    int id(){ return mId;}
    QString name(){ return mName;}

    bool isValid(){ return mId >= 0; }

    virtual void save(int _section);

    virtual void toJSon(QTextStream &ts);
};




class ProcessStream;
class Client;

class Channel : public UnitId
{
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup;

    ProcessStream* mStream = nullptr;

    QList<Client*> mClients;

public:
    Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool isEnabled);
    Channel(int _section);

    QString source(){ return mSource; }
    QString sourceBk(){ return mSourceBack; }
    int group(){ return mGroup; }
    void save(int _section);

    QString path(){ return QString("/%1").arg(mId); }

    ProcessStream* stream(){ return mStream; }

    Client* addClient(Client* c);
    void removeClient(Client* c);

    int clientsCount(){ return mClients.count(); }
    void sendStream(const QByteArray& data);

    void toJSon(QTextStream &ts);
};


typedef QList<int> ChannelsList; // group id, channel id

class Group : public UnitId
{
    ChannelsList mChannels;
public:
    Group(int _groupId, QString _name);
    Group(int _section);
    virtual ~Group(){}

    void add(int channelId);
    bool isInside(int channelId);
    void save(int _section);
    ChannelsList channels(){ return mChannels; }
};

class QTcpSocket;

class ChannelManager
{
    QMap<int, Channel*> mChannels;
    QMap<int, Group*> mGroups;

public:
    void init();

    Channel* channel(int id){ return mChannels[id]; }
    Group* group(int id){ return mGroups[id]; }

    Client* addClient(int channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    void removeClient(Client* client);
};

#endif // CHANNEL_H
