//#include <QNetworkAccessManager>
//#include <QNetworkConfiguration>

#include "process_network.h"
#include "logger.h"
#include "parser.h"
#include "tools.h"

#define PROCESS_NETWORK_STAT_DIR "/sys/class/net"

ProcessNetwork::ProcessNetwork(QObject *parent) :
    QObject(parent)
{
}

void ProcessNetwork::init(const QString &interfaceName, int refreshMsec)
{
    mInterface = interfaceName;
    mDir = QString("%1/%2/statistics/").arg(PROCESS_NETWORK_STAT_DIR).arg(mInterface);

    connect( &mTimer, SIGNAL(timeout()), this, SLOT(onUpdate()) );
    mTimer.start(refreshMsec);
}

QString ProcessNetwork::string()
{
    if( mTx < 0 || mRx < 0) {
        return QString();
    }
    return QString("%1/%2").arg(Tools::ebibytesString(mRxD)).arg(Tools::ebibytesString(mTxD));
}

void ProcessNetwork::onUpdate()
{
    QDateTime now = QDateTime::currentDateTime();

    QString strRx = Tools::fileReadAllUtf8(mDir + "rx_bytes");
    QString strTx = Tools::fileReadAllUtf8(mDir + "tx_bytes");
    qint64 tx = Parser::toValue<qint64>(strTx);
    qint64 rx = Parser::toValue<qint64>(strRx);

    if( mLastTime.isValid() ) {
        qint64 sec = mLastTime.secsTo(now);

        if( sec < 1) {
            return;
        }

        mTxD = (tx - mTx) / sec;
        mRxD = (rx - mRx) / sec;
    }

    mTx = tx;
    mRx = rx;
    mLastTime = now;
}
