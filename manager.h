#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QTimer>

class QFile;
class Server;
class ProcessTop;

class Manager : public QObject
{
    Q_OBJECT
    QFile* mStdOut = nullptr;

    Server* mServerPanel = nullptr;
    ProcessTop* mProcessTop  = nullptr;

    QTimer mTimerUpdate;

public:
    explicit Manager(QObject *parent = nullptr);
    ~Manager();

    void onCommand(const QString &cmd);
    void printHelp();


signals:

public slots:
    void onUpdate();
};

#endif // MANAGER_H
