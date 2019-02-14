//#include <QNetworkAccessManager>
//#include <QNetworkConfiguration>

#include "process_network.h"
#include "logger.h"
#include "parser.h"
#include "tools.h"

#define PROCESS_NETWORK_STAT_DIR "/sys/class/net/"

#define KiB 1024L
#define MiB (KiB*KiB)
#define GiB (KiB*MiB)
#define TiB (KiB*GiB)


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
    return QString("RX: %1, TX: %2").arg(toString(mRxD)).arg(toString(mTxD));
}

QString ProcessNetwork::toString(qint64 val)
{
    qreal result;
    qreal div;
    QString suffix;

    if( val > TiB ) {
        suffix = "TiB";
        div = static_cast<qreal>(TiB);
    } else  if( val > GiB ) {
        suffix = "GiB";
        div = static_cast<qreal>(GiB);
    } else if( val > MiB ) {
        suffix = "MiB";
        div = static_cast<qreal>(MiB);
    } else if( val > KiB ) {
        suffix = "KiB";
        div = static_cast<qreal>(KiB);
    } else  {
        suffix = "Bytes";
        div = 1;
    }

    result = static_cast<qreal>(val) / div;

    return QString("%1 %2").arg(result, 0, 'f', 1).arg(suffix);
}


void ProcessNetwork::onUpdate()
{
    QDateTime now = QDateTime::currentDateTime();

    QString strRx = Tools::readAllUtf8(mDir + "rx_bytes");
    QString strTx = Tools::readAllUtf8(mDir + "tx_bytes");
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
