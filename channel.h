#ifndef CHANNEL_H
#define CHANNEL_H

#include <QJsonObject>
#include <QVariant>
#include <QString>
#include <QList>

#include "unit_id.h"
#include "onetimeflag.h"

class ProcessStream;
class Client;
class ChannelManager;
class User;

class Channel : public UnitId
{
    Q_OBJECT

    friend void gEnableChannel(Channel* ch, bool is, int delay );

    bool mIsEnabled = false;
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup = -1;

    ProcessStream* mStream = nullptr;
    ProcessStream* mStreamBk = nullptr; // back stream if mStream doesn't work
    void createStreams(int delay);
    void deleteStreams();
    bool mHasStreams = false;

    typedef QList<Client*> ClientList;
    ClientList mClients;

    friend class ProcessTop;

    QString makeStreamCommand(bool isBackStream = false);

    unsigned long long mCpuPrev = 0;
    double mMemPerc = 0, mCpuPerc = 0;


    int mRestartSequenceTimeout = 0;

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
    Status mStatus = Status::NotRunning;
    ChannelManager* mManager = nullptr;

    void setEnabled(bool is, int delay = 0);
    void stop();

public:
    Channel(ChannelManager* _manager, int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled);
    Channel(ChannelManager* _manager, int _section, int _delay);
    void set(QString _name, QString _source, QString _sourceBack, QString _cmd, int _group);


    ~Channel();

    void overwriteId(int newId){ mId = newId; }

    QString source(){ return mSource; }
    QString sourceBk(){ return mSourceBack; }
    inline int group(){ return mGroup; }
    int memPerc();
    int cpuPerc();
    void save(int _section);

    QString path(){ return QString("/%1").arg(mId); }

    ProcessStream* activeStream();

    Client* addClient(Client* c);
    void removeClient(Client* c);

    ClientList clients(){ return mClients; }
    int clientsCount(){ return mClients.count(); }
    void sendStream(const QByteArray& data);
    void clearStream();

    void fromJSon(QJsonObject& json);
    QJsonObject toJSon(JsonMode mode = JsonMode::Refresh);
    static QJsonObject emptyJson();

    bool isEnabled(){ return mIsEnabled; }
    bool isStreaming();

    void updateStat(unsigned long long allMem, unsigned long long allCpu);

    void setStatus(Status s);

private slots:
    void onSet();

    void onPrimaryStart();
    void onPrimaryStarting();
    void onPrimaryStop();


    void onSecondaryStart();
    void onSecondaryStarting();
    void onSecondaryStop();

    void onSequenceRestart();

    void onEnabledLater();
};

void gEnableChannel(Channel* ch, bool is, int delay = 0 );

#endif // CHANNEL_H
