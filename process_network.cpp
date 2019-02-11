#include <QNetworkAccessManager>
#include <QNetworkConfiguration>

#include "process_network.h"
#include "logger.h"

#define PROCESS_IFCONFIG_CMD "ifconfig"

#define KiB 1024L
#define MiB (KiB*KiB)
#define GiB (KiB*MiB)
#define TiB (KiB*GiB)


ProcessNetwork::ProcessNetwork(QObject *parent) :
    Process ( "", 1000, false, parent)
{

}

void ProcessNetwork::init(const QString &interfaceName)
{
    setCmd( QString("%1 %2").arg(PROCESS_IFCONFIG_CMD).arg(interfaceName) );
    start();
}

QString ProcessNetwork::string()
{
    if( mTx < 0 || mRx < 0) {
        return QString();
    }

    return QString("RX: %1, TX: %2").arg(toString(mRxD)).arg(toString(mTxD));
}

qint64 ProcessNetwork::extractValaue(const QString &str, const QString& name)
{
    int start = str.indexOf(name);
    start = str.indexOf("bytes", start + 1) + 6;
    int end = str.indexOf( " ", start );

    QString strValue = str.mid(start, end - start);

    qint64 value;
    QTextStream ts( &strValue );
    ts >> value;

    return value;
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


void ProcessNetwork::onStdout(const QString &out)
{
    QDateTime now = QDateTime::currentDateTime();

    qint64 tx = extractValaue(out, "TX");
    qint64 rx = extractValaue(out, "RX");

    if( mLastTime.isValid() ) {
        qint64 sec = mLastTime.secsTo(now);
        mTxD = (tx - mTx) / sec;
        mRxD = (rx - mRx) / sec;
    }

    mTx = tx;
    mRx = rx;
    mLastTime = now;
}
