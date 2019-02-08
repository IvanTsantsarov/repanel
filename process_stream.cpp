#include "logger.h"
#include "channel.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel) :
    Process(terminalCmd, 1),
    mChanel(channel)
{
     Q_ASSERT(channel);
}

QString ProcessStream::describe()
{
    return QString("%1 Channel=%2 (%3)").arg(Process::describe()).arg(mChanel->id()).arg(mChanel->name());
}

void ProcessStream::onStdout(const QString &out)
{
    gLog.print(out);
}
