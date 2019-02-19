#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include <QElapsedTimer>

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Channel* mChanel;
    QString mInputInfo;

    float mOutputBitrate;
    QString mOutputBitrateSuffix;

    QElapsedTimer mNoStreamTimer;
    qint64 mNoStreamTimeout = -1;

public:
    ProcessStream(const QString& terminalCmd, Channel* channel, int delay = 0);
    QString describe();
    Channel* channel(){ return mChanel; }

    QString inputInfo() { return mInputInfo; }

    float outputBitrate(){ return mOutputBitrate;}
    QString outputBitrateSuffix(){ return mOutputBitrateSuffix;}

    bool isStream(){ return mNoStreamTimer.elapsed() > mNoStreamTimeout; }

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);
    void onStarted();

};



#endif // PROCESS_STREAM_H
