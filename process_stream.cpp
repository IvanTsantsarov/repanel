#include "logger.h"
#include "parser.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel, int delay) :
    Process(terminalCmd, 2000, delay ),
    mChanel(channel)
{
    Q_ASSERT(channel);
    setBinaryStdout(true);
    mNoStreamTimeout = gStreamsConfig.Int("noStreamTimeout");
}

QString ProcessStream::describe()
{
    return QString("%1 Channel=%2 (%3)").arg(Process::describe()).arg(mChanel->id()).arg(mChanel->name());
}



void ProcessStream::onStdoutBin(const QByteArray &data)
{
    mNoStreamTimer.restart();
    mChanel->sendStream(data);
}

void ProcessStream::onErrout(const QString &data)
{
    // trash begin
    gLog.debug(0, data);
    gLog.debug(0, "=================================================");
    gLog.debug(0, cmd() );
    gLog.debug(0, "-------------------------------------------------");
    // trash end

    Parser p(data);

    // stream just started - read input params
    if( p.exists("Input #0") ) {
        // gather here input info

        if( !p.goTo("bitrate:", true)) {
            return;
        }

        mInputInfo = p.firstLine();

        if( !p.goTo("Video:", true)) {
            return;
        }

        mInputInfo.append(p.firstLine());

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

void ProcessStream::onStarted()
{
    Process::onStarted();
    mNoStreamTimer.restart();
}

