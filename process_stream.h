#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Channel* mChanel;
    qint32 mBitrate = 0; // bitrate
public:
    ProcessStream(const QString& terminalCmd, Channel* channel, bool isStart);
    QString describe();
    Channel* channel(){ return mChanel; }

    qint32 bitrate(){ return mBitrate;}

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);

};

#endif // PROCESS_STREAM_H
