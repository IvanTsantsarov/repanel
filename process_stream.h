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

    float mOutputBitrate;
    QString mOutputBitrateSuffix;

    QTimer mCheckStreamingTimer;
    QElapsedTimer mNoStreamTimer;
    qint64 mBufferingStreamTimeout = -1;
    qint64 mNoStreamTimeout = -1;

public:

    enum struct Status {
        NotStreaming = 0,
        Buffering = 1,
        Streaming = 2
    };

private:
    Status mStatus;

public:

    ProcessStream(const QString& terminalCmd, Channel* channel, int delay = 0);
    ~ProcessStream();
    QString describe();
    Channel* channel(){ return mChanel; }

    QString inputInfo() { return mInputInfo; }

    float outputBitrate(){ return mOutputBitrate;}
    QString outputBitrateSuffix(){ return mOutputBitrateSuffix;}

    Status status() { return mStatus; }

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);
    void onStarted();

private slots:
    void onCheckStream();

signals:
    void onStreamingNotStarting();
    void onStreamingStopped();
    void onStreamingStart();
    void onStreamingRestart();

};



#endif // PROCESS_STREAM_H
