#ifndef PROCESS_IFCONFIG_H
#define PROCESS_IFCONFIG_H

#include <QDateTime>

#include "process.h"

class ProcessNetwork : public Process
{
    qint64 mRx = -1;
    qint64 mTx = -1;

    qint64 mRxD = -1;
    qint64 mTxD = -1;

    QDateTime mLastTime;
    qint64 extractValaue(const QString& str, const QString &name);
    QString toString(qint64 val);
public:
    ProcessNetwork(QObject* parent = nullptr);
    void init(const QString &interfaceName);
    QString string();

private:
    void onStdout(const QString &out);
};

#endif // PROCESS_IFCONFIG_H
