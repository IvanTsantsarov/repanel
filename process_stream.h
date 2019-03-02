#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include <QTimer>
#include <QElapsedTimer>

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Q_OBJECT

    Channel* mChanel;
    QString mInputInfo;

    qreal mOutputBitrate = 0.0;
    QString mOutputBitrateSuffix;

    QTimer mCheckStreamingTimer;
    QElapsedTimer mNoStreamTimer;
    qint64 mBufferingStreamTimeout = -1;
    qint64 mNoStreamTimeout = -1;
    uint mTimeToKill = 0;

    void streamStopped(bool isStopCheckTimer = true);

public:

    enum struct Status {
        NotStreaming = 0,
        Buffering = 1,
        Streaming = 2,
        Stopped = 3
    };

private:
    Status mStatus = Status::NotStreaming;

    bool mInputInfoChanged = false;
public:

    ProcessStream(const QString& terminalCmd, Channel* channel, int delay = 0);
    ~ProcessStream();
    QString describe();
    Channel* channel(){ return mChanel; }

    QString inputInfo() { return mInputInfo; }
    bool inputInfoChanged(bool isClear = true);

    qreal outputBitrate(){ return mOutputBitrate;}
    QString outputBitrateSuffix(){ return mOutputBitrateSuffix;}

    Status status() { return mStatus; }

    bool isNotStreaming(){ return Status::NotStreaming == mStatus; }
    bool isBuffering(){ return Status::Buffering == mStatus; }
    bool isStreaming(){ return Status::Streaming == mStatus; }
    bool isStopped(){ return Status::Stopped == mStatus; }

    virtual void terminate(bool noRestart = true, uint timeoutToKill = 0);

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);
    void onStarted();
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);

private slots:
    void onCheckStreamStart();
    void onCheckStream();

signals:
    void onStreamNotStarting();
    void onStreamStop();
    void onStreamStart();
};



#endif // PROCESS_STREAM_H
