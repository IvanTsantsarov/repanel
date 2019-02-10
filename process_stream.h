#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Channel* mChanel;
public:
    ProcessStream(const QString& terminalCmd, Channel* channel, bool isStart);
    QString describe();
    Channel* channel(){ return mChanel; }

protected:
    void onStdoutBin(const QByteArray& data);
    void onErrout(const QString& data);

};

#endif // PROCESS_STREAM_H
