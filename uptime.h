#ifndef UPTIME_H
#define UPTIME_H

#include <QDateTime>


class UpTime
{
    QDateTime mStart, mPause;
    bool mIsPaused = false;
    bool mIsResetOnPause = false;
public:
    UpTime(bool isPaused = false, bool isResetOnPause = false);

    QString string();
    void setPause(const bool is);
    bool paused(){ return mIsPaused; }
    void reset();
};

#endif // UPTIME_H
