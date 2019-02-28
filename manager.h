#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QMap>

class QFile;
class ServerPanel;
class ServerStream;
class ProcessTop;
class ChannelManager;
class Group;

class ProcessNetwork;
class UpTime;
class Channel;

class Manager : public QObject
{
    Q_OBJECT
    UpTime* mUpTime = nullptr;

    QFile* mStdOut = nullptr;

    ChannelManager* mChannelManager = nullptr;

    ServerPanel* mServerPanel = nullptr;
    ServerStream* mServerStream = nullptr;

    ProcessTop* mProcessTop  = nullptr;
    ProcessNetwork* mProcessNetwork  = nullptr;

    QTimer mTimerUpdate, mTimerOutput;
    QString mLastCommand = "help";

    void checkNetworkInterface(QString& ifaceName);
public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void init(QString ifaceName = QString());

    void onCommand(QString str);
    void printHelp();
    QString timeUp();

    QString header(bool isName = false);
    QJsonObject headerJSon();

    ChannelManager* cm(){ return mChannelManager; }

    QString printNetworkInterfaces();

    bool channelEnable(int id, bool is = true);
    bool channelDelete(int id);

    bool channelsEnable(int groupId, bool is);



signals:

public slots:
    void onUpdate();

};

#endif // MANAGER_H
