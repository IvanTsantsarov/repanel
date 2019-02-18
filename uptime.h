#ifndef UPTIME_H
#define UPTIME_H

#include <QDateTime>


class UpTime
{
    QDateTime mStart;
    void reset();
    bool mIsPaused = false;
public:
    UpTime();

    QString string();
    void setPause(bool is);
    bool paused(){ return mIsPaused; }

};

#endif // UPTIME_H
