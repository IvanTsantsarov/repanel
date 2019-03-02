#include <QTimer>
#include "logger.h"
#include "macros.h"
#include "parser.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel, int delay) :
    Process(terminalCmd, 0, delay ),
    mChanel(channel)
{
    Q_ASSERT(channel);
    setBinaryStdout(true);

    mTimeToKill = gStreamConfig.UInt("timeToKill");

    mBufferingStreamTimeout = gStreamConfig.Int("bufferingStreamTimeout");
    mNoStreamTimeout = gStreamConfig.Int("noStreamTimeout");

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

bool ProcessStream::inputInfoChanged(bool isClear)
{
    if( mInputInfoChanged ) {
        if( isClear ) {
            mInputInfoChanged = false;
        }
        return true;
    }

    return false;
}

void ProcessStream::terminate(bool noRestart, uint )
{
    mStatus = Status::Stopped;
    Process::terminate(noRestart, mTimeToKill);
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
        mInputInfoChanged = true;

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

    mOutputBitrate = p.firstDouble();
    mOutputBitrateSuffix = p.firstChunk();
}


void ProcessStream::onStdoutBin(const QByteArray &data)
{
    if( Status::Stopped == mStatus ) {
        return;
    }

    if( Status::Streaming != mStatus ) {
        mStatus = Status::Streaming;
        emit onStreamStart();
        if( !mCheckStreamingTimer.isActive() ) {
            mCheckStreamingTimer.start(INT(mNoStreamTimeout));
        }
    }

    mChanel->sendStream(data);
    mNoStreamTimer.restart();
}


void ProcessStream::onStarted()
{
    mStatus = Status::Buffering;
    Process::onStarted();
    mNoStreamTimer.restart();

    QTimer::singleShot(INT(mBufferingStreamTimeout), this, SLOT(onCheckStreamStart()) );
}


void ProcessStream::onCheckStreamStart()
{
    if( !isRunning() ) {
        // do not check if proccess is not running
        // it already received "finished" signal maybe
        return;
    }

    if( mNoStreamTimer.elapsed() > mBufferingStreamTimeout ) {
        gLog.error(1, QString("Stream channel %1 buffering timeout.").arg(mChanel->id()));
        streamStopped();
    }
}


void ProcessStream::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Process::onFinished(exitCode, exitStatus);
    streamStopped();
}


void ProcessStream::onCheckStream()
{
    if( Status::Streaming == mStatus ) {
        return;
    }

    if( Status::Streaming == mStatus &&
      ( mNoStreamTimer.elapsed() > mNoStreamTimeout )) {
        streamStopped();
    }
}

void ProcessStream::streamStopped(bool isStopCheckTimer)
{
    mStatus = Status::NotStreaming;

    mOutputBitrate = 0.0;
    mOutputBitrateSuffix = "";

    if( isStopCheckTimer ) {
        mCheckStreamingTimer.stop();
    }

    mNoStreamTimer.restart();
    emit onStreamStop();
}
