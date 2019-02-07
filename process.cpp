#include <QTimer>
#include "logger.h"
#include "process.h"
#include "macros.h"


Process::Process(const QString& cmd, uint restartTimout, QObject *parent ):
    QObject(parent),
    mCmd(cmd),
    mRestartTimout(restartTimout)
{
    mProcess = new QProcess();

    connect( mProcess, SIGNAL(readyReadStandardOutput()), this, SLOT(onReadyReadStdout()) );
    connect( mProcess, SIGNAL(readyReadStandardError()), this, SLOT(onReadyReadError()) );

    connect(mProcess, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
            [=](int exitCode, QProcess::ExitStatus exitStatus){

        if( mIsVerbose ) {
            gLog.info(QString("Process %1 (%2) finished with code %3 and status %4")
                      .arg(mProcess->program())
                      .arg(mProcess->processId())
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

        gLog.error(QString("Process %1 (%2) error %2:%3")
                   .arg(mProcess->program())
                   .arg(mProcess->processId())
                   .arg(errorCode)
                   .arg(errorString) );
    });

    mProcess->start(cmd);
}

Process::~Process()
{
    mRestartTimout = 0;

    delete mProcess;
    mProcess = nullptr;
}

void Process::onRestart()
{
    mProcess->start(mCmd);
}

void Process::onReadyReadStdout()
{
    onStdout(QString::fromUtf8(mProcess->readAllStandardOutput()));
}

void Process::onReadyReadError()
{
    gLog.error(QString::fromUtf8(mProcess->readAllStandardError()));
}

