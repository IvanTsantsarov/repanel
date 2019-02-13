#include "logger.h"
#include "parser.h"
#include "channel.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel, bool isStart) :
    Process(terminalCmd, 2000, isStart),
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
    mChanel->sendStream(data);
}

void ProcessStream::onErrout(const QString &data)
{
    Parser p(data);

    if( !p.goTo("Stream #0") ) {
        return ;
    }

    QString str = p.String("Video:", ",");

}
