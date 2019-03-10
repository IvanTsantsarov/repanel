#include <QThread>

#include "channel.h"
#include "channel_manager.h"
#include "macros.h"
#include "logger.h"
#include "tools.h"
#include "parser.h"
#include "process_top.h"
#include "process_stream.h"
#include "settings.h"


#define PROCESS_TOP_CMD "top -b -n 1"

void ProcessTop::prepareCmd()
{
    QString cmd = PROCESS_TOP_CMD;
    QList<Channel*> list = mManager->channelsFromGroup();
    int index = 0;
    mProcesses.clear();
    foreach( Channel* ch, list){

        Process* stream = ch->activeStream();
        qint64 pid = stream ? stream->pid() : 0;

        if( !pid ) {
            // skip not started processes
            continue;
        }

        cmd.append(QString(" -p%1").arg(pid));
        mProcesses[pid] = ch->id();
        index ++;
    }

    if( !index) {
        cmd.append("-p0");
    }

    setCmd(cmd);
}

ProcessTop::ProcessTop(ChannelManager* channelManager, QObject *parent) :
    Process ( PROCESS_TOP_CMD "0", 1000, 0, parent), // trash 0 restart timeout must be 1000
    mManager(channelManager)
{
    mMemAll = mMemFree = mMemUsed = 0;
    mCPU = mMemUsedPerc = 0;

}

void ProcessTop::init()
{
    mIsOverallCpu = gPanelConfig.Bool("overallCpuUsage");
    mCpuCoresNum = QThread::idealThreadCount();
}

QString ProcessTop::string()
{
    return QString("CPU:%1% MEM:%2").arg(mCPU).arg(stringMem());
}

QString ProcessTop::stringCpu()
{
    return QString("%1%").arg(mCPU);
}

QString ProcessTop::stringMem()
{
    return QString("%1% %2/%3")
            .arg(mMemUsedPerc)
            .arg(Tools::ebibytesString(mMemUsed * 1024))
            .arg(Tools::ebibytesString(mMemAll * 1024));
}


void ProcessTop::onStdout(const QString &out)
{
    Parser p(out);

    if( !p.goTo("Cpu", true) ) {
        return;
    }

    QString str = p.String(":", "us");
    mCPU = qRound( Tools::str2double(str) );

    if( !p.goTo("Mem") ) {
        return;
    }

    mMemAll = p.value<quint64>(":", "total");
    mMemFree = p.value<quint64>(",", "free");
    // mMemUsed = p.value<quint64>(",", "used");
    // calculate it instead of reading it
    mMemUsed = mMemAll - mMemFree;



    mMemUsedPerc = INT(100 * mMemUsed / mMemAll);

    if( !mProcesses.count() ) {
        // not necessary to continue if no streams
        return;
    }

    // parse all processes
    if( !p.goTo("COMMAND", true)) {
        return;
    }

    while( p.goTo("\n", true) ) {
        int pid = p.firstInt();
        p.skipSpaceChunks(8);

        QString cpu = p.tillChar(' ');
        p.skipSpaceChunks(1);
        QString mem = p.tillChar(' ');

        Channel* ch = mManager->channel( mProcesses[pid] );
        if( ch ) {
            ch->mCpuPerc = Parser::toValue<int>(cpu);

            if( mIsOverallCpu ) {
                ch->mCpuPerc /= mCpuCoresNum;
            }
            ch->mMemPerc = Parser::toValue<int>(mem);
        }
    }

}

void ProcessTop::onStarted()
{
    Process::onStarted();
    prepareCmd();
}
