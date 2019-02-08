#ifndef PROCESS_STREAM_H
#define PROCESS_STREAM_H

#include "process.h"

class Channel;

class ProcessStream : public Process
{
    Channel* mChanel;
public:
    ProcessStream(const QString& terminalCmd, Channel* channel, int verbose);
    QString describe();
    Channel* channel();

protected:
    void onStdout(const QString& out);

};

#endif // PROCESS_STREAM_H
