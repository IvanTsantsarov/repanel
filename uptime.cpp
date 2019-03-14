#include "uptime.h"
#include "macros.h"


void UpTime::reset()
{
    if( mIsPaused ) {
        mPause = QDateTime::currentDateTime();
    } else {
        mStart = QDateTime::currentDateTime();
    }

}

UpTime::UpTime(bool isPaused, bool isResetOnPause )
{
    mIsResetOnPause = isResetOnPause;
    mIsPaused = isPaused;
    reset();
}


#define DAY_IN_SECONDS (60*60*24)
QString UpTime::string()
{
    qint64 sec = mIsPaused ?
                mPause.secsTo(QDateTime::currentDateTime()) :
                mStart.secsTo(QDateTime::currentDateTime());

    qint64 days = sec / DAY_IN_SECONDS;
    sec -= days * DAY_IN_SECONDS;
    QTime t = QTime(0, 0).addSecs(INT(sec));

    if( days ) {
        return QString("%1d:%2").arg(static_cast<int>(days)).arg(t.toString("hh:mm:ss"));
    }

    return QString("%1").arg(t.toString("hh:mm:ss"));

    // return QString("%1d:%2").arg(static_cast<int>(days)).arg(t.toString("hh'h':mm'm':ss's'"));
}

void UpTime::setPause(const bool is)
{
    if( is == mIsPaused ) {
        return;
    }

    mIsPaused = is;

    if( mIsResetOnPause ) {
        reset();
    }

}
