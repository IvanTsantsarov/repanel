#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QDateTime>
#include <QTimer>
#include <QMap>

class QFile;
class ServerPanel;
class ProcessTop;
class Channel;
class Group;

class Manager : public QObject
{
    Q_OBJECT
    QDateTime mStart;
    QFile* mStdOut = nullptr;

    ServerPanel* mServerPanel = nullptr;
    ProcessTop* mProcessTop  = nullptr;

    QTimer mTimerUpdate;

    QMap<int, Channel*> mChannels;
    QMap<int, Group*> mGroups;

    int mVerbose = 0;

public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void init();

    void onCommand(const QString &cmd);
    void printHelp();
    QString timeUp();

    int verbose(){ return mVerbose;}
    void setVerbose(int v);

signals:

public slots:
    void onUpdate();
};

#endif // MANAGER_H
