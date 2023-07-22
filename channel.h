#ifndef CHANNEL_H
#define CHANNEL_H

#include <QJsonObject>
#include <QVariant>
#include <QString>
#include <QList>

#include "unit_id.h"
// #include "onetimeflag.h"

class ProcessStream;
class Client;
class ChannelManager;
class User;
class UpTime;

class Channel : public UnitId
{
    Q_OBJECT

    friend void gEnableChannel(Channel* ch, bool is);

    bool mIsEnabled = false;
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup = -1;

    ProcessStream* mStream = nullptr;
    ProcessStream* mStreamBk = nullptr; // back stream if mStream doesn't work
    ProcessStream* mCurrentStream = nullptr; // mStream or mStreamBk
    void createStreams();
    void deleteStreams();
    bool mHasStreams = false;

    typedef QList<Client*> ClientList;
    ClientList mClients;

    friend class ProcessTop;

    QString makeStreamCommand(bool isBackStream = false);

    unsigned long long mCpuPrev = 0;
    int mMemPerc = 0, mCpuPerc = 0;
    unsigned long long mMem = 0;

    static quint64 mMaxMem;

    int mRestartSequenceTimeout = 0;

    UpTime* mUpTime = nullptr;


public:
    enum struct Status {
        NotRunning = 0,     // white
        AboutToStart = 1,       // light gray
        Starting = 2,       // yellow br
        Running = 3,        // green
        AboutToStartBk = 4,     // dark gray
        StartingBk = 5,     // yellow
        RunningBk = 6,      // blue
        Error = 7           // red
    };
private:
    Status mStatus = Status::NotRunning;
    ChannelManager* mManager = nullptr;

    void startDelayed(bool isMainStream);
public:
    Channel(ChannelManager* _manager, int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled);
    Channel(ChannelManager* _manager, int _section );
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
    ProcessStream* currentStream() { return mCurrentStream; }

    bool isAboutToStart();
    bool isStarting();

    Client* addClient(Client* c);
    void removeClient(Client* c);

    ClientList clients(){ return mClients; }
    int clientsCount(){ return mClients.count(); }
    void sendStream(const QByteArray& data);


    void fromJSon(QJsonObject& json);
    QJsonObject toJSon(JsonMode mode = JsonMode::Refresh);
    static QJsonObject emptyJson();

    bool isEnabled(){ return mIsEnabled; }
    bool isStreaming();

    void updateStat(unsigned long long allMem);

    void setStatus(Status s);

    void setEnabled(bool is);
    void stop();

    bool hasAliveProcess();

    static void initStatic();

private slots:
    void onSet();

    void onPrimaryStart();
    void onPrimaryStarting();
    void onPrimaryStop();


    void onSecondaryStart();
    void onSecondaryStarting();
    void onSecondaryStop();

    void onSequenceRestart();
};

void gEnableChannel(Channel* ch, bool is);

#endif // CHANNEL_H
