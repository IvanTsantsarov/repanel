#include <QTextStream>

#include "macros.h"
#include "logger.h"
#include "process_top.h"

#define PROCESS_TOP_CMD "top -b -p "

ProcessTop::ProcessTop(QObject *parent) :
    Process ( PROCESS_TOP_CMD "999999", 1000, parent)
{


}

QString ProcessTop::string()
{
    return QString("CPU: %1% MEM: %2%").arg(mCPU).arg(mMemUsedPerc);
}

void ProcessTop::onStdout(const QString &out)
{
    int start, end;
    QString valueStr;

    start = out.indexOf("Cpu");
    if( start < 0) {
        // Cpu row not here
        return;
    }

    // Parse cpu loading
    start = out.indexOf(':', start ) + 1;
    end = out.indexOf("us", start + 1) - 1;

    valueStr = out.mid(start, end - start).trimmed().replace(',', '.');
    QTextStream(&valueStr) >> mCPU;

    start = out.indexOf("Mem");
    if( start < 0 ) {
        // Mem row not here
        return;
    }

    // Parce all memory
    start = out.indexOf(':', start ) + 1;
    end = out.indexOf("total", start) -1;
    valueStr = out.mid(start, end - start).trimmed();
    QTextStream(&valueStr) >> mMemAll;

    // Parce free memory
    start = out.indexOf(',', end + 1) + 1;
    end = out.indexOf("free", start) - 1;
    valueStr = out.mid(start, end - start).trimmed();
    QTextStream(&valueStr) >> mMemFree;

    // Parce free memory
    start = out.indexOf(',', end + 1) + 1;
    end = out.indexOf("used", start) - 1;
    valueStr = out.mid(start, end - start).trimmed();
    QTextStream(&valueStr) >> mMemUsed;

    mMemUsedPerc = INT(100 * mMemUsed / mMemAll);
}
