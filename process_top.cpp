


#include "macros.h"
#include "logger.h"
#include "tools.h"
#include "parser.h"
#include "process_top.h"

#define PROCESS_TOP_CMD "top -b -p "

ProcessTop::ProcessTop(QObject *parent) :
    Process ( PROCESS_TOP_CMD "999999", 1000, 0, parent)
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
}
