#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QTimer>
#include <QMap>

class QFile;
class Server;
class ProcessTop;
class Channel;
class Group;

class Manager : public QObject
{
    Q_OBJECT
    QFile* mStdOut = nullptr;

    Server* mServerPanel = nullptr;
    ProcessTop* mProcessTop  = nullptr;

    QTimer mTimerUpdate;

    QMap<int, Channel*> mChannels;
    QMap<int, Group*> mGroups;

public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void init();

    void onCommand(const QString &cmd);
    void printHelp();


signals:

public slots:
    void onUpdate();
};

#endif // MANAGER_H
