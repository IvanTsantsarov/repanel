#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QMap>

#include "console_reader.h"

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

    bool mIsRegistered = false;

    const static QString gCommandsText;

    typedef struct {
        QStringList mParamsDesired;
        QStringList mParamsMandatory;
        QString mHelp;
        QString getWholeCmd(const QString& cmdPure) const {
            QString result = cmdPure;

            foreach( QString p, mParamsMandatory) {
                result.append( QString(" <%1>").arg(p) );
            }

            foreach( QString p, mParamsDesired) {
                result.append( QString(" [%1]").arg(p) );
            }

            return result;
        }
    }Cmd;

    QMap<QString, Cmd> mCommands;
    typedef QMap<QString, Cmd>::iterator CmdIterator;
    QStringList mCommandsUsed;
    int mCommandsUsedIndex;

    CmdIterator mCommandsCurrrentIt;
    QString mCommandPart, mCommandsFirst;

    void parseCommands();


public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void init();

    void onCommand(QString str);
    void printHelp();
    QString timeUp();

    QJsonObject headerJSon();

    ChannelManager* cm(){ return mChannelManager; }

    QString printNetworkInterfaces();

    bool isRegistered(){ return mIsRegistered; }
    QString getMac() { return mMac; }
    QString getDefaultIp(){ return mDefaultIP; }

private slots:
#ifdef CONSOLE_READER
    void keyPressed(ConsoleReader::Key key);
    void onConsoleInput();
#endif
public slots:
    void onUpdate();


};

#endif // MANAGER_H
