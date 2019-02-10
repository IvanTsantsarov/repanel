#ifndef PROCESS_TOP_H
#define PROCESS_TOP_H

#include "process.h"

class ProcessTop : public Process
{
    quint64 mMemAll, mMemFree, mMemUsed;
    int mCPU, mMemUsedPerc;
public:
    ProcessTop(QObject* parent = nullptr);

    QString string();
protected:
    void onStdout(const QString& out);

};

#endif // PROCESS_TOP_H
