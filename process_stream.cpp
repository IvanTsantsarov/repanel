#include "logger.h"
#include "parser.h"
#include "channel.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel, int delay) :
    Process(terminalCmd, 2000, delay ),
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

    // stream just started - read input params
    if( p.exists("ffmpeg version") ) {
        // gather here input info

        return;
    }

    // read on-thy-fly params
    if( !p.goTo("frame=", true)) {
        return;
    }

    if( !p.goTo("bitrate=", true)) {
        return;
    }

    mOutputBitrate = p.firstFloat();
    mOutputBitrateSuffix = p.firstChunk();

 //  gLog.print(data);
}

