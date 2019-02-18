#ifndef UPTIME_H
#define UPTIME_H

#include <QDateTime>


class UpTime
{
    QDateTime mStart, mPause;
    void reset();
    bool mIsPaused = false;
public:
    UpTime();

    QString string();
    void setPause(const bool is);
    bool paused(){ return mIsPaused; }

};

#endif // UPTIME_H
