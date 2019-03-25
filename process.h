#ifndef PROCESS_H
#define PROCESS_H

#include <QProcess>

class UpTime;
class QTimer;

class Process : public QObject
{
    Q_OBJECT

    QString mCmd;
    QProcess* mProcess = nullptr;
    UpTime* mUpTime = nullptr;

    uint mRestartTimout = 0;
    uint mTimeToKill = 0;

    bool mIsBinaryStdout = false;
    bool mIsAboutToStart = false;

    static bool mFastKill;

    unsigned long long mCpuLast = 0;
    int mCpuPerc = -1;


protected:

public:
    // if restartTimeout == 0: no restart
    Process(const QString &cmd, uint restartTimout, int delayStart = 0, QObject *parent = nullptr);
    void setBinaryStdout(bool is){ mIsBinaryStdout = is; }

    virtual ~Process();
    QProcess* process(){ return mProcess; }
    bool keepAlive(){ return 0 != mRestartTimout; }
    void setCmd(const QString& cmd){ mCmd = cmd; }
    void setRestartTimout(uint msec){ mRestartTimout = msec; }
    virtual void terminate(bool noRestart, uint timeoutToKill = 3000);
    bool isAlive();
    void kill(bool noRestart = true);
    void start(int delayStart = 0);
    virtual QString describe();
    qint64 pid();
    QString uptime();

    QString cmd(){ return mCmd; }

    bool isAboutToStart(){ return mIsAboutToStart; }
    bool isRunning();
    static void setFastKill(bool fastKill);


    bool stats(int& cpuPerc, unsigned long long &mem);

protected:
    virtual void onStdout(const QString& ) { }
    virtual void onStdoutBin(const QByteArray& ) { }

    virtual void onErrout(const QString& ) { }
    virtual void onErroutBin(const QByteArray& ) { }

    virtual void onFinished(int exitCode, QProcess::ExitStatus exitStatus);


protected slots:
    virtual void onStart();
    virtual void onStarted();
    virtual void onRestart();
    virtual void onKill();
    virtual void onTerminate();
    virtual void onUndead();

private slots:
    void onReadyReadStdout();
    void onReadyReadError();
    void onStartRemote();
};





#endif // PROCESS_H
