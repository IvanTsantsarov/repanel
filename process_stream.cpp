#include <QTimer>
#include "logger.h"
#include "macros.h"
#include "parser.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"


QRegularExpression ProcessStream::mInputInfoRegExp("Stream #[0-9]:[0-9]");

ProcessStream::ProcessStream(const QString &terminalCmd, Channel *channel) :
    Process(terminalCmd, 0, -1 ),
    mChanel(channel)
{
    Q_ASSERT(channel);
    setBinaryStdout(true);

    mTimeToKill = gStreamConfig.UInt("timeToKill");
    mBufferingStreamTimeout = gStreamConfig.Int("bufferingStreamTimeout");
    mNoStreamTimeout = gStreamConfig.Int("noStreamTimeout");
    mMaxStderrRows = gStreamConfig.UInt("maxStderrRows");

    connect( &mCheckStreamingTimer, SIGNAL(timeout()), this, SLOT(onCheckStream()) );

    mStatus = Status::NotStreaming;

}

ProcessStream::~ProcessStream()
{
    mStatus = Status::Stopped;
    mCheckStreamingTimer.stop();
    disconnect( &mCheckStreamingTimer, SIGNAL(timeout()), this, SLOT(onCheckStream()) );
}

QString ProcessStream::describe()
{
    return QString("%1 Channel=%2 (%3)").arg(Process::describe()).arg(mChanel->id()).arg(mChanel->name());
}

QString ProcessStream::stderrString(const QString& delimeter)
{
    QString result;
    foreach( QString row, mStderr) {
        result.append(row);
        result.append(delimeter);
    }
    return result;
}

void ProcessStream::terminate(bool noRestart, uint )
{
    mStatus = Status::Stopped;
    Process::terminate(noRestart, mTimeToKill);
}

void ProcessStream::onErrout(const QString &data)
{
    // gLog.debug(0, data); // trash

    mStderr.append(data);
    if( mStderr.count() > mMaxStderrRows ) {
        mStderr.removeFirst();
    }

    Parser p(data);

    // stream just started - read input params
    if( p.exists("Input #") ) {
        mIsInputBufferInfo = true;
        mInputBufferInfo.clear();
        mInputInfo.clear();
        // gather here input info
    }

    if( mIsInputBufferInfo ) {
        if( p.exists("Output #") ) {
            mIsInputBufferInfo = false;
            mInputBufferInfo.append(p.String("", "Output #"));
            analyzeOutputBufferInfo();
        } else {
            mInputBufferInfo.append(data);
        }
    }

    // read on-thy-fly params from this line
    // frame= 1499 fps= 37 q=-1.0 Lsize=   10691kB time=00:00:59.99 bitrate=1459.8kbits/s speed=1.48x

    if( !p.goTo("fps=", true)) {
        return;
    }

    mOutputFPS = p.firstInt();

    if( !p.goTo("q=", true)) {
        return;
    }

    mOutputQ = p.firstDouble();


    if( !p.goTo("frame=", true)) {
        return;
    }

    if( !p.goTo("bitrate=", true)) {
        return;
    }

    mOutputBitrate = p.firstDouble();
    mOutputBitrateSuffix = p.firstChunk();

    if( !p.goTo("speed=", true)) {
        return;
    }

    mOutputSpeed = p.firstDouble();
}

void ProcessStream::analyzeOutputBufferInfo()
{
    mInputInfo.clear();

    Parser p(mInputBufferInfo);

    bool isFirstLine = true;
    while( p.goTo(mInputInfoRegExp)) {
        if( !isFirstLine ) {
            mInputInfo.append(HTML_BREAK);
        } else {
            isFirstLine = false;
        }

        mInputInfo.append( p.firstLine() );

        if( !p.increment() ) {
            break;
        }
    }
}

void ProcessStream::onStdoutBin(const QByteArray &data)
{
#ifdef QT_5
    QMutexLocker locker(QMutex);
#else
    QMutexLocker<QMutex> locker(QMutex);
#endif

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
    mStatus = Status::Starting;
    Process::onStarted();
    mNoStreamTimer.restart();

    emit onStreamStarting();

    QTimer::singleShot(INT(mBufferingStreamTimeout), this, SLOT(onCheckStreamStart()) );
}


void ProcessStream::onCheckStreamStart()
{
    if( !isRunning() || Status::Streaming == mStatus ) {
        return;
    }

    gLog.error(1, QString("Channel stream %1 starting timeout of %2").arg(mChanel->id()).arg(mBufferingStreamTimeout));
    terminate(false);
}

void ProcessStream::onCheckStream()
{
    if( !isRunning() || Status::Streaming == mStatus ) {
        return;
    }

    if( mNoStreamTimer.elapsed() > mNoStreamTimeout ) {
        gLog.error(1, QString("Channel stream %1 timeout.").arg(mChanel->id()));
        terminate(false);
    }
}


void ProcessStream::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Process::onFinished(exitCode, exitStatus);
    streamStopped();
}



void ProcessStream::streamStopped()
{
    mStatus = Status::NotStreaming;

    mOutputBitrate = 0.0;
    mOutputBitrateSuffix = "";

    mCheckStreamingTimer.stop();
    emit onStreamStop();
}
