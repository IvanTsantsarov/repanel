#ifndef PROCESS_H
#define PROCESS_H

#include <QProcess>

class Process : public QObject
{
    Q_OBJECT

    QProcess* mProcess = nullptr;

    QString mCmd;
    uint mRestartTimout;
    uint mTimeToKill;

    bool mIsBinaryStdout = false;
protected:
    int mVerbose = false;

public:

    Process(const QString &cmd, uint restartTimout, int verbose, QObject *parent = nullptr);
    void setBinaryStdout(bool is){ mIsBinaryStdout = is; }
    void setVerbose(int v){ mVerbose = v; }
    virtual ~Process();
    QProcess* process(){ return mProcess; }
    bool keepAlive(){ return 0 != mRestartTimout; }
    void setCmd(const QString& cmd){ mCmd = cmd; }
    void setRestartTimout(uint msec){ mRestartTimout = msec; }
    void terminate(bool noRestart, uint timeoutToKill = 3000);
    bool isAlive();
    virtual QString describe();
protected:
    virtual void onStdout(const QString& ) { }
    virtual void onStdoutBin(const QByteArray& ) { }

    virtual void onErrout(const QString& ) { }
    virtual void onErroutBin(const QByteArray& ) { }

protected slots:
    virtual void onRestart();
    virtual void onKill();
    virtual void onUndead();

private slots:
    void onReadyReadStdout();
    void onReadyReadError();
};



#endif // PROCESS_H
