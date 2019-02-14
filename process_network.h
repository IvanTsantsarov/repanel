#ifndef PROCESS_IFCONFIG_H
#define PROCESS_IFCONFIG_H

#include <QDateTime>
#include <QTimer>

class ProcessNetwork : public QObject
{
    Q_OBJECT
    qint64 mRx = -1;
    qint64 mTx = -1;

    qint64 mRxD = -1;
    qint64 mTxD = -1;

    QDateTime mLastTime;
    QString mInterface;
    QString toString(qint64 val);
    QTimer mTimer;
    QString mDir;

public:
    ProcessNetwork(QObject* parent = nullptr);
    void init(const QString &interfaceName, int refreshMsec);
    QString string();

private:
    void onStdout(const QString &out);

private slots:
    void onUpdate();
};

#endif // PROCESS_IFCONFIG_H
