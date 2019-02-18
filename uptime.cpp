#include "uptime.h"
#include "macros.h"


void UpTime::reset()
{
    mStart = QDateTime::currentDateTime();
}

UpTime::UpTime()
{
    reset();
}


#define DAY_IN_SECONDS (60*60*24)
QString UpTime::string()
{
    qint64 sec = mStart.secsTo(QDateTime::currentDateTime());
    qint64 days = sec / DAY_IN_SECONDS;
    sec -= days * DAY_IN_SECONDS;
    QTime t = QTime(0, 0).addSecs(INT(sec));

    return QString("%1d:%2h:%3m:%4s")
            .arg(static_cast<int>(days)).arg(t.hour()).arg(t.minute()).arg(t.second());
}

void UpTime::setPause(bool is)
{
    mIsPaused = is;
}
