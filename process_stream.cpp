#include "logger.h"
#include "channel.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel, int verbose) :
    Process(terminalCmd, 2000, verbose),
    mChanel(channel)
{
    Q_ASSERT(channel);
    setBinaryStdout(true);
}

QString ProcessStream::describe()
{
    return QString("%1 Channel=%2 (%3)").arg(Process::describe()).arg(mChanel->id()).arg(mChanel->name());
}

void ProcessStream::onStdoutBin(const QByteArray &data)
{
    mChanel->sendStream(data); // trash comment
}

void ProcessStream::onErrout(const QString &data)
{

}
