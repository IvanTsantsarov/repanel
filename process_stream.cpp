#include <QTimer>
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

    mBufferingStreamTimeout = gStreamsConfig.Int("bufferingStreamTimeout");
    mNoStreamTimeout = gStreamsConfig.Int("noStreamTimeout");

    connect( &mCheckStreamingTimer, SIGNAL(timeout()), this, SLOT(onCheckStream()) );

    mStatus = Status::NotStreaming;
}

ProcessStream::~ProcessStream()
{
    disconnect( &mCheckStreamingTimer, SIGNAL(timeout()), this, SLOT(onCheckStream()) );
}

QString ProcessStream::describe()
{
    return QString("%1 Channel=%2 (%3)").arg(Process::describe()).arg(mChanel->id()).arg(mChanel->name());
}



void ProcessStream::onStdoutBin(const QByteArray &data)
{
    bool startTimer = false;

    if( Status::Buffering == mStatus ) {
        emit onStreamingStart();
        startTimer = true;
    } else if( Status::NotStreaming == mStatus ) {
        emit onStreamingRestart();
        startTimer = true;
    }

    if( startTimer) {
        mCheckStreamingTimer.start(mNoStreamTimeout);
    }

    mStatus = Status::Streaming;

    mChanel->sendStream(data);
    mNoStreamTimer.restart();
}

void ProcessStream::onCheckStream()
{
    if( Status::Streaming == mStatus ) {
        return;
    }

    bool stopTimer = false;
    if( Status::Buffering == mStatus && mNoStreamTimer.elapsed() > mBufferingStreamTimeout ) {
        emit onStreamingNotStarting();
        stopTimer = true;
    } else if( Status::NotStreaming == mStatus && mNoStreamTimer.elapsed() > mNoStreamTimeout ) {
        emit onStreamingStopped();
        stopTimer = true;
    }

    if( stopTimer ) {
        mCheckStreamingTimer.stop();
    }
}

void ProcessStream::onErrout(const QString &data)
{
    // gLog.debug(0, data); // trash

    Parser p(data);

    // stream just started - read input params
    if( p.exists("Metadata") ) {
        // gather here input info

        // Video
        if( !p.goTo("Stream #0:0:", true)) {
            return;
        }

        mInputInfo = p.firstLine();

        // Audio
        if( !p.goTo("Stream #0:1:", true)) {
            return;
        }

        mInputInfo.append("\n");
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
}


void ProcessStream::onStarted()
{
    mStatus = Status::Buffering;
    Process::onStarted();
    mNoStreamTimer.restart();
    mCheckStreamingTimer.start(mBufferingStreamTimeout);
}


