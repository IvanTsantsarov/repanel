#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

#include <QObject>
#include <QTimer>
#include <QDateTime>

class ChannelManager;



class SystemInfo : public QObject
{
    Q_OBJECT

public:
    struct DeviceInfo {
        QString mType;
        QString mVendor;
        QString mModel;
    };

    QStringList mCPUs;

    typedef QList<DeviceInfo> DevicesList;

private:
    QString mStringPCIs;
    DevicesList mDevicesPCI;
    QString mStringCPUs;

    // Network
    QString mInterface;
    QString mNetworkDir;
    qint64 mRx = 0;
    qint64 mTx = 0;

    qint64 mRxD = 0;
    qint64 mTxD = 0;

    // Cpu & Mem
    quint64 mMemAll = 0;
    quint64 mMemFree = 0;
    quint64 mMemUsed = 0;
    int mMemUsedPerc = 0;

    qint64 mCpuBusy = 0;
    double mCpuPerc = 0.0;


    // Common
    QDateTime mLastTime;
    QTimer mTimer;

    void updateNetwork(qint64 intervalMsec);
    void updateCpuMem();
    void updateChannels();

    ChannelManager* mChannelManager = nullptr;
public:
    explicit SystemInfo(ChannelManager* cm, QObject *parent = nullptr);

    void init(const QString &interfaceName, int refreshMsec);

    QString stringNetwork();
    QString stringCpu();
    QString stringMem();
    QStringList listVGAs();
    QStringList listNetint();
    QStringList listCPUs();

    DevicesList devicesPCI(const QString& type);

signals:

private slots:
    void onUpdate();
    void onUpdateOnce();
};

#endif // SYSTEM_INFO_H
