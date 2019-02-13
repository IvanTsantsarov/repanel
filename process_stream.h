#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Channel* mChanel;
    QString mInputBitrate;
    QString mInputBitrateSuffix;

    float mOutputBitrate;
    QString mOutputBitrateSuffix;

public:
    ProcessStream(const QString& terminalCmd, Channel* channel, int delay = 0);
    QString describe();
    Channel* channel(){ return mChanel; }

    QString inputBitrate(){ return mInputBitrate;}

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);

};

#endif // PROCESS_STREAM_H
