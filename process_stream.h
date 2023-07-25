#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include <QRegularExpression>
#include <QTimer>
#include <QElapsedTimer>

#include "process.h"
#include "onetimeflag.h"

class Channel;

class ProcessStream : public Process
{
    Q_OBJECT

    Channel* mChanel;
    QString mInputInfo;

    qreal mOutputBitrate = 0.0;
    QString mOutputBitrateSuffix;
    uint mOutputFPS = 0.0;
    qreal mOutputSpeed = 0.0;
    qreal mOutputQ = 0.0;

    QTimer mCheckStreamingTimer;
    QElapsedTimer mNoStreamTimer;
    qint64 mBufferingStreamTimeout = -1;
    qint64 mNoStreamTimeout = -1;
    uint mTimeToKill = 0;
    int mMaxStderrRows = 0;

    QString mInputBufferInfo;
    bool mIsInputBufferInfo = false;
    static QRegularExpression mInputInfoRegExp;

    void analyzeOutputBufferInfo();

    void streamStopped();
    QList<QString> mStderr;

public:

    enum struct Status {
        NotStreaming = 0,
        Starting = 1,
        Streaming = 2,
        Stopped = 3
    };

private:
    Status mStatus = Status::NotStreaming;

public:

    ProcessStream(const QString& terminalCmd, Channel* channel);
    ~ProcessStream();
    QString describe();
    Channel* channel(){ return mChanel; }

    QString inputInfo() { return mInputInfo; }

    qreal outputBitrate(){ return mOutputBitrate;}
    QString outputBitrateSuffix(){ return mOutputBitrateSuffix;}
    uint outputFPS(){ return mOutputFPS;}
    qreal outputSpeed(){ return mOutputSpeed;}
    qreal outputQ(){ return mOutputQ;}

    Status status() { return mStatus; }

    QString stderrString(const QString &delimeter);

    bool isNotStreaming(){ return Status::NotStreaming == mStatus; }
    bool isStarting(){ return Status::Starting == mStatus; }
    bool isStreaming(){ return Status::Streaming == mStatus; }
    bool isStopped(){ return Status::Stopped == mStatus; }

    virtual void terminate(bool noRestart = true, uint timeoutToKill = 0);

    OneTimeFlag mInputInfoChanged;
protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);
    void onStarted();
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);

private slots:
    void onCheckStreamStart();
    void onCheckStream();

signals:
    void onStreamStop();
    void onStreamStart();
    void onStreamStarting();
};



#endif // PROCESS_STREAM_H
