#include <QTimer>
#include <QCoreApplication>
#include <QThread>

#include "logger.h"
#include "process.h"
#include "macros.h"
#include "uptime.h"
#include "os.h"

bool Process::mFastKill;

void Process::setFastKill(bool fastKill)
{
    mFastKill = fastKill;
}

bool Process::stats(int &cpuPerc, unsigned long long &mem)
{
    if( !OS::processStats(pid(), mem, mCpuLast, mCpuPerc)) {
        return false;
    }
    cpuPerc = mCpuPerc;
    return true;
}

Process::Process(const QString& cmd, uint restartTimout, int delayStart, QObject *parent ):
    QObject(parent),
    mCmd(cmd),
    mRestartTimout(restartTimout)
{

    mProcess = new QProcess();
    mUpTime = new UpTime;
    //mTimerStartRemote = new QTimer(this);

    connect( mProcess, SIGNAL(started()), this, SLOT(onStarted()) );

#ifndef QT_OLD_VERSION
    connect( mProcess, SIGNAL(terminate()), this, SLOT(onTerminate()) );
    connect( mProcess, SIGNAL(kill()), this, SLOT(onKill()) );
#endif

    connect( mProcess, SIGNAL(readyReadStandardOutput()), this, SLOT(onReadyReadStdout()) );
    connect( mProcess, SIGNAL(readyReadStandardError()), this, SLOT(onReadyReadError()) );

    connect(mProcess, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            [=](int exitCode, QProcess::ExitStatus exitStatus){

        mIsAboutToStart = false;
        onFinished( exitCode, exitStatus );
    });

#if QT_OLD_VERSION
    connect(mProcess, static_cast<void(QProcess::*)(QProcess::ProcessError)>(&QProcess::error),
#else
    connect(mProcess, static_cast<void(QProcess::*)(QProcess::ProcessError)>(&QProcess::errorOccurred),
#endif
            [=](QProcess::ProcessError errorCode){
        QString errorString;        
        switch(errorCode)
        {
        case QProcess::FailedToStart: errorString = "Failed to start"; break;
        case QProcess::Crashed: errorString = "Crashed"; break;
        case QProcess::Timedout: errorString = "Timeout"; break;
        case QProcess::WriteError: errorString = "Write error"; break;
        case QProcess::ReadError: errorString = "Read error"; break;
        case QProcess::UnknownError: errorString = "Unknown error"; break;
        }
        gLog.error(0, QString("%1 error %2:%3")
                   .arg(describe())
                   .arg(errorCode)
                   .arg(errorString) );
    });

    gLog.info( 3, QString("Starting %1...").arg(describe()) );

    mUpTime->setPause(true);

    if( delayStart < 0 ) {
        return;
    }

    start(delayStart);
}

Process::~Process()
{
    if( isAlive() ) {

        if( mRestartTimout ) {

            gLog.info(0, QString("Waiting for %1 to finish job...").arg(describe()) );

            mRestartTimout = 0;
            mProcess->waitForFinished(2000);
            if( isAlive() ) {

                gLog.info(0, QString("Process %1 not finished. Terminating...").arg(describe()) );

                terminate(true, 3000);
                mProcess->waitForFinished(4000); // TODO: fix it
            }
        }
    }

    delete mProcess;
    mProcess = nullptr;

    delete mUpTime;
    mUpTime = nullptr;
}


void Process::terminate(bool noRestart, uint timeoutToKill)
{
    // kill without terminate
    if( Process::mFastKill ) {
        kill(noRestart);
        return;
    }


    if( noRestart ) {
        mRestartTimout = 0;
    }

    gLog.info(0, QString("Terminating %1...").arg(describe()) );

    mProcess->terminate();

    mTimeToKill = timeoutToKill;
    QTimer::singleShot(INT(mTimeToKill), this, SLOT(onKill()));
}

bool Process::isAlive()
{
    QProcess::ProcessState state = mProcess->state();
    return state != QProcess::NotRunning;
}

void Process::kill(bool noRestart)
{
    if( noRestart ) {
        mRestartTimout = 0;
    }

    mProcess->kill();
    QTimer::singleShot(INT(mTimeToKill), this, SLOT(onUndead()));
}

void Process::start(int delayStart)
{
    mIsAboutToStart = true;

    Q_ASSERT( QThread::currentThread() == qApp->thread() );
    if( !delayStart) {
        mProcess->start(mCmd);
    }else {
        QTimer::singleShot(delayStart, this, SLOT(onStart()));
    }
}


QString Process::describe()
{
    return QString("Process \"%1\" (%2)")
            .arg(mProcess->program())
            .arg(mProcess->pid() ? QString("%1").arg(mProcess->pid()) : "<not running>");
}

qint64 Process::pid()
{
    Q_ASSERT(mProcess);
    return mProcess->pid();
}

QString Process::uptime()
{
    return mUpTime->string();
}

bool Process::isRunning()
{
   return mProcess->state() == QProcess::Running;
}

void Process::onStart()
{
    gLog.info( 3, QString("Starting %1...").arg(describe()) );
    mProcess->start(mCmd);
}

void Process::onStarted()
{
    mIsAboutToStart = false;
    gLog.info( 2, QString("Started %1!").arg(describe()) );
    mUpTime->setPause(false);
}

void Process::onRestart()
{
    gLog.info( 3, QString("Restarting %1...").arg(describe()) );
    mProcess->start(mCmd);
}

void Process::onKill()
{
    if( isAlive() ) {
        gLog.warning(1, QString("%1 not terminated for %2 msec. Trying to kill...").arg(describe()).arg(mTimeToKill));
        kill();
    } else {
        gLog.info(1, QString("%1 terminated.").arg(describe()));
    }
}

void Process::onTerminate()
{
    gLog.info(1, QString("%1 terminated! %1 ").arg(describe()));
}


void Process::onUndead()
{
    if( pid() ) {
        gLog.error(1, QString("%1 can't die for timeout of %3 msec")
                   .arg(pid())
                   .arg(mTimeToKill) );
    } else {
        gLog.error(1, QString("%1 obviously died for misterious reasons 😕")
                   .arg(pid())
                   .arg(mTimeToKill) );
    }

}

void Process::onReadyReadStdout()
{
    if( mIsBinaryStdout ) {
        onStdoutBin( mProcess->readAllStandardOutput() );
    }else {
        onStdout(QString::fromUtf8(mProcess->readAllStandardOutput()));
    }
}

void Process::onReadyReadError()
{
    QString str = QString::fromUtf8(mProcess->readAllStandardError());
    gLog.error(2, str);
    onErrout(str);
}

void Process::onStartRemote()
{
    gLog.info( 2, QString("Starting remote %1...").arg(describe()) );
    mProcess->start(mCmd);
}


void Process::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    mUpTime->setPause(true);

    gLog.info(3, QString("%1 finished with code %3 and status %4")
              .arg(describe())
              .arg(exitCode)
              .arg(exitStatus) );


    if( mRestartTimout ) {
        QTimer::singleShot(INT(mRestartTimout), this, SLOT(onRestart()));
    }
}
