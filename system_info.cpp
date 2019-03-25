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

///////////////////////////////////////////////////////////////////////////////////////////////////
/// Network
///////////////////////////////////////////////////////////////////////////////////////////////////

QString SystemInfo::stringNetwork()
{
    if( mTx < 0 || mRx < 0) {
        return QString();
    }
    return QString("%1/%2").arg(Tools::ebibitsString(mRxD)).arg(Tools::ebibitsString(mTxD));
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


QString SystemInfo::stringCpuMem()
{
    return QString("CPU:%1% MEM:%2").arg(Tools::double2str(mCpuPerc)).arg(stringMem());
}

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
        ch->updateStat(mMemAll, mCpuBusy);
    }

}

