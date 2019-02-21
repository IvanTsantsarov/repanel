#ifndef PROCESS_TOP_H
#define PROCESS_TOP_H

#include "process.h"
#include <QMap>

class ChannelManager;

class ProcessTop : public Process
{
    quint64 mMemAll, mMemFree, mMemUsed;
    int mCPU, mMemUsedPerc;
    ChannelManager* mManager = nullptr;

    void prepareCmd();
    QMap<qint64, int> mProcesses; //<Process::pid, Process::mId>
    bool mIsOverallCpu = false;
    int mCpuCoresNum = 1;
public:
    ProcessTop(ChannelManager* channelManager, QObject* parent = nullptr);
    void init();

    QString string();
    QString stringCpu();
    QString stringMem();

protected:
    void onStdout(const QString& out);

protected slots:
    virtual void onStarted();

};

#endif // PROCESS_TOP_H
