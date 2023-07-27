#include "system_info.h"
#include "logger.h"
#include "parser.h"
#include "channel_manager.h"
#include "os.h"
#include "tools.h"
#include "macros.h"
#include "channel.h"

#define SYSINFO_NETWORK_STAT_DIR "/sys/class/net"


SystemInfo::SystemInfo(ChannelManager* cm, QObject *parent) :
    QObject(parent), mChannelManager(cm)
{

}

void SystemInfo::init(const QString &interfaceName, int refreshMsec)
{
    mInterface = interfaceName;
    mNetworkDir = QString("%1/%2/statistics/").arg(SYSINFO_NETWORK_STAT_DIR).arg(mInterface);


    connect( &mTimer, SIGNAL(timeout()), this, SLOT(onUpdate()) );
    mTimer.start(refreshMsec);

    gOS.runShellCmd("lspci -mm", 300, &mStringPCIs);
    gOS.runShellCmd("lscpu --json", 300, &mStringCPUs);
    QTimer::singleShot(2000, this, SLOT(onUpdateOnce()));
}

void SystemInfo::onUpdate()
{
    QDateTime now = QDateTime::currentDateTime();

    qint64 intervalMsec = -1;
    if( mLastTime.isValid() ) {
        intervalMsec = mLastTime.msecsTo(now);
        updateNetwork(intervalMsec);
    }

    updateCpuMem();
    updateChannels();

    mLastTime = now;
}

void SystemInfo::onUpdateOnce()
{
    if( !mStringPCIs.isEmpty()) {
        // update PCI
        QStringList rows = mStringPCIs.split('\n');
        mDevicesPCI.reserve(rows.count());

        QChar quotes = '\"';

        foreach( QString row, rows) {
            DeviceInfo info;
            int start = row.indexOf(quotes) + 1;
            int end = row.indexOf(quotes, start);
            info.mType = row.mid(start, end - start);
            start = row.indexOf(quotes, end + 1) + 1;
            end = row.indexOf(quotes, start);
            info.mVendor = row.mid(start, end - start);
            start = row.indexOf(quotes, end + 1) + 1;
            end = row.indexOf(quotes, start);
            info.mModel = row.mid(start, end - start);
            mDevicesPCI.append(info);
        }
    } else {
        gLog.error(0, "lspci not working. Is it installed?");
    }

    if( !mStringCPUs.isEmpty()) {
        QJsonDocument doc = Tools::jsonFromString(mStringCPUs);
        QJsonObject json = doc.object();
        QJsonArray arr = json["lscpu"].toArray();

        for( auto i = 0; i < arr.count(); i ++) {
            QJsonObject row = arr[i].toObject();
            if( "Model name:" == row["field"].toString() ) {
                mCPUs.append(row["data"].toString());
            }
        }
    }else {
        gLog.error(0, "lscpu not working. Is it installed?");
    }
}

///////////////////////////////////////////////////////////////////////////////////////////////////
/// Network
///////////////////////////////////////////////////////////////////////////////////////////////////

QString SystemInfo::stringNetwork()
{
    if( mTx < 0 || mRx < 0) {
        return QString();
    }
    return QString("%1/%2").arg(Tools::ebibitsString(mTxD)).arg(Tools::ebibitsString(mRxD));
}

void SystemInfo::updateNetwork(qint64 intervalMsec)
{
    QString strRx = Tools::fileReadAllUtf8(mNetworkDir + "rx_bytes");
    QString strTx = Tools::fileReadAllUtf8(mNetworkDir + "tx_bytes");
    qint64 tx = Parser::toValue<qint64>(strTx);
    qint64 rx = Parser::toValue<qint64>(strRx);

    if( intervalMsec > 0) {
        double invInterval = 1.0 / static_cast<double>(intervalMsec) * 1000.0;
        mTxD = qRound( static_cast<double>(tx - mTx) * invInterval );
        mRxD = qRound( static_cast<double>(rx - mRx) * invInterval );
    }

    mTx = tx;
    mRx = rx;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
/// Cpu & Mem
///////////////////////////////////////////////////////////////////////////////////////////////////


QString SystemInfo::stringCpu()
{
    return STR1("%1%", qRound(mCpuPerc));
}

QString SystemInfo::stringMem()
{
    return QString("%1% %2/%3")
            .arg(mMemUsedPerc)
            .arg(Tools::ebibytesString(mMemUsed))
            .arg(Tools::ebibytesString(mMemAll));
}

QStringList SystemInfo::listVGAs()
{
    QStringList result;
    DevicesList ls = devicesPCI("VGA");
    foreach( DeviceInfo info, ls) {
        result.append(info.mModel);
    }

    return result;
}

QStringList SystemInfo::listNetint()
{
    return QStringList();
}

QStringList SystemInfo::listCPUs()
{
    return mCPUs;
}

SystemInfo::DevicesList SystemInfo::devicesPCI(const QString &type)
{
    DevicesList ls;

    foreach(DeviceInfo info, mDevicesPCI) {
        if( info.mType.indexOf(type) >= 0 ) {
            ls.append(info);
        }
    }

    return ls;
}

void SystemInfo::updateCpuMem()
{
    mCpuPerc = gOS.cpuUsage(&mCpuBusy);

    mMemAll = OS::memAll();
    mMemFree = OS::memFree();
    mMemUsed = mMemAll - mMemFree;
    mMemUsedPerc = OS::memUsedPerc();
}

///////////////////////////////////////////////////////////////////////////////////////////////////
/// Channels
///////////////////////////////////////////////////////////////////////////////////////////////////

void SystemInfo::updateChannels()
{
    ChannelManager::ChannelList list = mChannelManager->channelsFromGroup();
    foreach(Channel* ch, list) {
        ch->updateStat(mMemAll);
    }

}

