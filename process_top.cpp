#include "channel.h"
#include "macros.h"
#include "logger.h"
#include "tools.h"
#include "parser.h"
#include "process_top.h"
#include "process_stream.h"

#define PROCESS_TOP_CMD "top -b"

void ProcessTop::prepareCmd()
{
    QString cmd = PROCESS_TOP_CMD;
    QList<Channel*> list = mManager->channelsFromGroup();
    int index = 0;
    mProcesses.clear();
    foreach( Channel* ch, list){
        qint64 pid = ch->stream()->pid();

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
    Process ( PROCESS_TOP_CMD "0", 1000, 0, parent),
    mManager(channelManager)
{

}

QString ProcessTop::string()
{
    return QString("CPU: %1% MEM: %2%").arg(mCPU).arg(mMemUsedPerc);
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
    mMemUsed = p.value<quint64>(",", "used");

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
        gLog.print(p.remains());
        int pid = p.firstInt();
        p.skipSpaceChunks(8);

        QString cpu = p.tillChar(' ');
        QString mem = p.tillChar(' ');

        Channel* ch = mManager->channel( mProcesses[pid] );
        if( ch ) {
            ch->mCpuPerc = Parser::toValue<int>(cpu);
            ch->mMemPerc = Parser::toValue<int>(mem);
        }


    }

}

void ProcessTop::onStart()
{
    prepareCmd();
    Process::onStart();
}

void ProcessTop::onRestart()
{
    prepareCmd();
    Process::onRestart();
}
