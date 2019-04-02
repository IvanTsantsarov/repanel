#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/sysinfo.h>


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
#include "macros.h"

#define SCRIPT_DIR "scripts/"
#define SCRIPT_UPDATE "update.sh"
#define SCRIPT_START "repanel.sh"
#define SCRIPT_BACKUP "backup.sh"

#define FILE_USERS "users"

#define UPDATE_SOUNDS_INTERVAL 1000


OS gOS;



OS::OS()
{

}

void OS::createFromRes(const QString& dirName, const QString& fileName, bool isExecutable)
{
    // copy update script in current directory
    QFile file(fileName);
    QFile fileResource( STR2(":/res/%1%2",dirName, fileName) );

    if( !file.exists() ) {
        if( !fileResource.copy(fileName) ) {
            QByteArray ba = STR1( "Error: cannot copy %1",fileName).toUtf8();
            printf( "%.*s", ba.size(), ba.data() );
        }else if( isExecutable ){
#ifdef Q_OS_LINUX
            runShellCmd( STR1("chmod a+x %1", fileName) );
#endif
        }
    }
}

void OS::init()
{
    // populate cpu info struct
    cpuUsage();

    // super user password for executing linux commands
    mSuPass = gPanelConfig.String("rootPass");

    createFromRes(SCRIPT_DIR, SCRIPT_UPDATE, true);
    createFromRes(SCRIPT_DIR, SCRIPT_START, true);
    createFromRes(SCRIPT_DIR, SCRIPT_BACKUP, true);
    createFromRes("", FILE_USERS, false);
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

qulonglong OS::memAll()
{
    struct sysinfo meminfo;
    sysinfo(&meminfo);
    return meminfo.totalram * meminfo.mem_unit;
}

qulonglong OS::memFree()
{
    struct sysinfo meminfo;
    sysinfo(&meminfo);
    return meminfo.freeram * meminfo.mem_unit;
}

qulonglong OS::memUsed()
{
    struct sysinfo meminfo;
    sysinfo(&meminfo);
    qulonglong total = meminfo.totalram - meminfo.freeram;
    total *= meminfo.mem_unit;
    return total;
}

double OS::memUsedPerc()
{
    struct sysinfo meminfo;
    sysinfo(&meminfo);
    double total = 100.0 * static_cast<double>(meminfo.totalram - meminfo.freeram) /
            static_cast<double>(meminfo.totalram);
    return qBound( 0.0, total, 100.0 );
}

double OS::cpuUsage(qint64* busy)
{
    QFile file("/proc/stat");
    file.open(QIODevice::ReadOnly);
    QByteArray line = file.readLine();
    file.close();

    unsigned long long int usertime, nicetime, systemtime, idletime;
    unsigned long long int ioWait, irq, softIrq, steal, guest, guestnice;

    ioWait = irq = softIrq = steal = guest = guestnice = 0;
    sscanf(line.data(), "cpu  %16llu %16llu %16llu %16llu %16llu %16llu %16llu %16llu %16llu %16llu",
           &usertime, &nicetime, &systemtime, &idletime, &ioWait, &irq, &softIrq, &steal, &guest, &guestnice);

    usertime = usertime - guest;
    nicetime = nicetime - guestnice;

    CpuInfo info, infoDelta;
    info.mBusy = usertime + nicetime + systemtime + irq + softIrq + steal;
    info.mIdle = idletime + ioWait;
    info.mTotal = info.mBusy + info.mIdle;

    infoDelta.mIdle = info.mIdle - mCpuInfo.mIdle;
    infoDelta.mBusy = info.mBusy - mCpuInfo.mBusy;
    infoDelta.mTotal = info.mTotal - mCpuInfo.mTotal;

    if( busy ) {
        *busy = infoDelta.mBusy;
    }

    mCpuInfo = info;

    return qBound( 0.0, static_cast<double>(infoDelta.mBusy) / static_cast<double>(infoDelta.mTotal) * 100.0, 100.0 );
}

bool OS::processStats(qint64 pid, unsigned long long& mem, unsigned long long& cpu, int &cpu_perc)
{
    QFile file( QString("/proc/%1/stat").arg(pid) );
    if( !file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QByteArray line = file.readLine();
    file.close();

    const char* ptr = line.data();

    ptr = skipParamsSpaces(ptr, 13);
    Q_ASSERT(*ptr);
    unsigned long long utime, stime, cutime, cstime;
    sscanf(ptr, "%16llu %16llu %16llu %16llu", &utime, &stime, &cutime, &cstime);
    unsigned long long newCpu = utime + stime + cutime + cstime;

    cpu_perc = qRound( static_cast<double>(newCpu - cpu) * 100.0
                       / static_cast<double>(sysconf(_SC_CLK_TCK)) );

    if( cpu_perc < 0 )  {
        cpu_perc = 0;
    }

    cpu = newCpu;

    ptr = skipParamsSpaces(ptr, 10);
    Q_ASSERT(*ptr);
    sscanf(ptr, "%16llu ", &mem);
    mem *= static_cast<unsigned long long>(sysconf(_SC_PAGESIZE));

    return true;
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
    gLog.flush();
    QCoreApplication::exit(EXIT_CODE_RESTART);
}

