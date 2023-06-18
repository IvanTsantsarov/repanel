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

class SystemInfo;
class UpTime;
class Channel;

class Game;

class Manager : public QObject
{
    Q_OBJECT
    UpTime* mUpTime = nullptr;

    QFile* mStdOut = nullptr;

    ChannelManager* mChannelManager = nullptr;

    ServerPanel* mServerPanel = nullptr;
    ServerStream* mServerStream = nullptr;

    SystemInfo* mSystemInfo = nullptr;

    QTimer mTimerUpdate, mTimerOutput;
    QString mLastCommand = "help";

    QString mMac, mDefaultIP;
    QString getNetworkInterface();


    Game* mGame = nullptr;

    bool mIsRegistered = false;
public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void init();

    void onCommand(QString str);
    void printHelp();
    QString timeUp();

    QString header(bool isName = false);
    QJsonObject headerJSon();

    ChannelManager* cm(){ return mChannelManager; }

    QString printNetworkInterfaces();

    bool isRegistered(){ return mIsRegistered; }
    QString getMac() { return mMac; }
    QString getDefaultIp(){ return mDefaultIP; }

signals:

public slots:
    void onUpdate();

};

#endif // MANAGER_H
