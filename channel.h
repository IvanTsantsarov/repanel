#ifndef CHANNEL_H
#define CHANNEL_H

#include <QJsonObject>
#include <QVariant>
#include <QString>
#include <QList>

#include "unit_id.h"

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
    bool isStreaming();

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


#endif // CHANNEL_H
