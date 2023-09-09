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

    gOS.runShellCmd("init_rsrc", 100, &mShellContexts[init_rsrc]); // init Netint hardware
    gOS.runShellCmd("lspci -mm", 300, &mShellContexts[lspci]);
    gOS.runShellCmd("lscpu --json", 400, &mShellContexts[lscpu]);
    gOS.runShellCmd("ni_rsrc_list", 1000, &mShellContexts[ni_rsrc_list]);
    // gOS.runShellCmd("echo 7812 | sudo -S ni_rsrc_list", 1000, &mShellContexts[ni_rsrc_list]);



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



    if( !mIsInitNetint && mShellContexts[init_rsrc].isDone() ) {
        // get available Netint hardware
        mIsInitNetint = true;
    }

    if( !mIsInitNetintList && mShellContexts[ni_rsrc_list].isDone() ) {

        const QString& str = mShellContexts[ni_rsrc_list].mErr;

        int index = str.indexOf("Device #");

        if( 0 > index) {
            if( str.indexOf("CODERS_LCK_NAME: Permission denied") >= 0 ) {
                gLog.error(0, "NetInt Device# permission denied! Try to run repanel as root.");
            }else {
                gLog.error(0, "NetInt Device# not found. Netint software may be not installed. Try in terminal 'ni_rsrc_list'.");
            }
        }

        while( index >= 0) {
            index = str.indexOf("Model number:", index);
            if(index < 0) {
                gLog.error(0, "Netint model number not found");
                break;
            }
            index += 13;
            int end = str.indexOf('\n', index);
            if(end < 0) {
                gLog.error(0, "Netint line no end");
                break;
            }

            QString model = str.mid(index, end - index).trimmed();
            mNetints.append(model);
            index = str.indexOf("Device #", index);
        }

        mIsInitNetintList = true;
    }


    // update PCI
    if( !mIsInitPci && mShellContexts[lspci].isDone() ) {
        QStringList rows = mShellContexts[lspci].mOut.split('\n');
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

        mIsInitPci = true;
    }

    if( !mIsInitCpu && mShellContexts[lscpu].isDone() ) {
        QJsonDocument doc = Tools::jsonFromString(mShellContexts[lscpu].mOut);
        QJsonObject json = doc.object();
        QJsonArray arr = json["lscpu"].toArray();

        for( auto i = 0; i < arr.count(); i ++) {
            QJsonObject row = arr[i].toObject();
            if( "Model name:" == row["field"].toString() ) {
                mCPUs.append(row["data"].toString());
            }
        }

        mIsInitCpu = true;
    }

}

void SystemInfo::onUpdateOnce()
{
    if( !mShellContexts[init_rsrc].isDone() ) {
        gLog.info(0, "NetInt hardware/software maybe not installed.");
    }

    if( !mShellContexts[lspci].isDone() ) {
        gLog.error(0, "lspci not working after a big interval. Is it installed?");
    }

    if( !mShellContexts[lscpu].isDone() ) {
        gLog.error(0, "lscpu not working after a big interval. Is it installed?");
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
    return mNetints;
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

