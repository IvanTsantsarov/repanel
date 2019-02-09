#include <QTimer>
#include "logger.h"
#include "process.h"
#include "macros.h"


Process::Process(const QString& cmd, uint restartTimout, int verbose, QObject *parent ):
    QObject(parent),
    mCmd(cmd),
    mRestartTimout(restartTimout),
    mVerbose(verbose)
{
    mProcess = new QProcess();

    connect( mProcess, SIGNAL(readyReadStandardOutput()), this, SLOT(onReadyReadStdout()) );
    connect( mProcess, SIGNAL(readyReadStandardError()), this, SLOT(onReadyReadError()) );

    connect(mProcess, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            [=](int exitCode, QProcess::ExitStatus exitStatus){

        if( mVerbose > 2 ) {
            gLog.info(QString("%1 finished with code %3 and status %4")
                      .arg(describe())
                      .arg(exitCode)
                      .arg(exitStatus) );
        }

        if( mRestartTimout ) {
            QTimer::singleShot(INT(mRestartTimout), this, SLOT(onRestart()));
        }
    });

    connect(mProcess, static_cast<void(QProcess::*)(QProcess::ProcessError)>(&QProcess::errorOccurred),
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

        if( mVerbose ) {
            gLog.error(QString("%1 error %2:%3")
                       .arg(describe())
                       .arg(errorCode)
                       .arg(errorString) );
        }
    });

    if( mVerbose > 2 ) {
        gLog.info( QString("Starting %1...").arg(describe()) );
    }

    mProcess->start(cmd);
}

Process::~Process()
{
    if( isAlive() ) {

        if( mRestartTimout ) {
            if( mVerbose ) {
                gLog.info( QString("Waiting for %1 to finish job...").arg(describe()) );
            }
            mRestartTimout = 0;
            mProcess->waitForFinished(2000);
            if( isAlive() ) {
                if( mVerbose ) {
                    gLog.info( QString("Process %1 not finished. Terminating...").arg(describe()) );
                }
                terminate(true, 3000);
                mProcess->waitForFinished(4000);
            }
        }
    }


    delete mProcess;
    mProcess = nullptr;
}


void Process::terminate(bool noRestart, uint timeoutToKill)
{
    if( noRestart ) {
        mRestartTimout = 0;
    }

    if( mVerbose ) {
        gLog.info( QString("Terminating %1...").arg(describe()) );
    }

    mProcess->terminate();

    mTimeToKill = timeoutToKill;
    QTimer::singleShot(INT(mTimeToKill), this, SLOT(onKill()));
}

bool Process::isAlive()
{
    return mProcess->state() != QProcess::NotRunning;
}

QString Process::describe()
{
    return QString("Process \"%1\" (%2)")
            .arg(mProcess->pid())
            .arg(mProcess->program());
}

void Process::onRestart()
{
    if( mVerbose > 1 ) {
        gLog.info( QString("Restarting %1...").arg(describe()) );
    }

    mProcess->start(mCmd);
}

void Process::onKill()
{
    if( isAlive() ) {

        if( mVerbose ) {
            gLog.warning( QString("%1 not terminated for %2 msec. Trying to kill...").arg(describe()).arg(mTimeToKill));
        }

        mProcess->kill();
        QTimer::singleShot(INT(mTimeToKill), this, SLOT(onUndead()));
    }
}

void Process::onUndead()
{
    if( mVerbose ) {
        gLog.error( QString("%1 can't die for timeout of %3 msec")
                    .arg(describe())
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

    if( mVerbose > 1 ) {
        gLog.error(str);
    }

    onErrout(str);
}



