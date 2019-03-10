#include <unistd.h>
#include <stdlib.h>

#include <QThread>
#include <QDir>
#include <QMap>
#include <QDebug>
#include <QFile>
#include <QProcess>
#include <QCoreApplication>
#include <QProcess>


#include "os.h"
#include "logger.h"
#include "settings.h"
#include "exit_codes.h"

#define SCRIPT_UPDATE "update.sh"
#define SCRIPT_START "start.sh"

#define UPDATE_SOUNDS_INTERVAL 1000

OS gOS;


OS::OS()
{

}

void OS::init()
{
    // super user password for executing linux commands
    mSuPass = gPanelConfig.String("rootPass");

    // copy update script in current directory
    QFile fileUpdate(SCRIPT_UPDATE);
    QFile fileResource(":/res/scripts/" SCRIPT_UPDATE);
    if( !fileUpdate.remove() ) {
        printf("Error: cannot remove " SCRIPT_UPDATE);
    }

    if( !fileResource.copy(SCRIPT_UPDATE) ) {
        printf("Error: cannot copy " SCRIPT_UPDATE);
    }

    QFile fileStart(SCRIPT_START);
    QFile fileResourceStart(":/res/scripts/" SCRIPT_START);
    if( !fileStart.remove() ) {
        printf("Error: cannot remove " SCRIPT_START);
    }

    if( !fileResourceStart.copy(SCRIPT_START) ) {
        printf("Error: cannot remove " SCRIPT_START);
    }

#ifdef Q_OS_LINUX
    runShellCmd("chmod a+x " SCRIPT_UPDATE);
    runShellCmd("chmod a+x " SCRIPT_START);
#endif

}

void OS::chmod(QString path, QString mode, bool isRoot)
{
    runShellCmd( QString("chmod %1 %2").arg(mode).arg(path), isRoot);
}

bool OS::shuthdown()
{
    return gOS.runShellCmd("shutdown -P now", true);
}

bool OS::restart()
{
    return gOS.runShellCmd("shutdown -r now", true);
}


bool OS::fileExists(const QString &filePath)
{
    return QFile::exists(filePath);
}

long OS::memAll()
{
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    return pages * page_size;
}

long OS::memFree()
{
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    return sysconf(_SC_AVPHYS_PAGES) * page_size;
}


bool OS::runShellCmd(QString cmd, bool isRoot, QString* out, int *exitCode, bool isAsync)
{
	QProcess process1;
	QByteArray buffer;
	bool retval = false;

	if( !isRoot)
	{
		process1.start( cmd );

        if( isAsync ) {
            return true;
        }

        if(!process1.waitForStarted())
        {
            gLog.error(1, QString("Process %1 waitForStarted() returns false!").arg(cmd));
			return false;
        }

        retval = process1.waitForFinished();
        QByteArray strOut = process1.readAllStandardOutput();
        buffer.append(strOut);
        QByteArray strErr = process1.readAllStandardError();
        buffer.append(strErr);

        QString str;
        QTextStream ts(&str);

        ts << cmd << "\nexit:" << process1.exitCode() << "\nstdout:" << QString::fromUtf8(strOut) << "\nstderr:" << QString::fromUtf8(strErr);
        gLog.info(2, str);

		if( out)
            *out = QString::fromUtf8(buffer);

        if( !retval)
            gLog.error(1, QString("Process %1 waitForFinished() error: %2!").arg(cmd).arg(process1.errorString()));

        if( exitCode )
            *exitCode = process1.exitCode();

        return retval;
	}

	QProcess process2;
	process1.setStandardOutputProcess(&process2);

	process1.start( QString("echo %1").arg(mSuPass) );
	process2.start( QString("sudo -S %1").arg(cmd) );
	process2.setProcessChannelMode(QProcess::ForwardedChannels);

    if( isAsync ) {
        return true;
    }

	// Wait for it to start
	if(!process1.waitForStarted())
		return false;


	// To be fair: you only need to wait here for a bit with shutdown,
	// but I will still leave the rest here for a generic solution
    while ((retval = process2.waitForFinished()))
		buffer.append(process2.readAll());

	if( !retval )
	{
        gLog.error(1, QString("%1:%2").arg(cmd).arg(process2.errorString()));
		return false;
	}

    return true;
}

QProcess* OS::runProcess(QString cmd, bool isDetached)
{
    QProcess* process = new QProcess();

    if( isDetached ) {
        process->startDetached(cmd);
    } else {
        process->start(cmd);
    }

    return process;
}


void OS::startAppBackground()
{
    QStringList args( QCoreApplication::applicationDirPath() );
    QProcess::startDetached( QCoreApplication::applicationFilePath(), args );
    QCoreApplication::quit();
    exit(0);
}

void OS::restartApp()
{
    QCoreApplication::exit(EXIT_CODE_RESTART);
}

