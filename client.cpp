#include <QTcpSocket>
#include <QHostAddress>
#include <QTimer>

#include "tools.h"
#include "client.h"
#include "logger.h"
#include "macros.h"

int Client::mGlobalId = 10;

Client::Client(int _channelId, const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mChannelId(_channelId), mIp(_ip), mAgent(_agent), mSocket(_socket)
{
    mId = ++ mGlobalId;
    gLog.counterRegister(COUNTER_CLIENT_SOCKET, "Client socket");

    connect( &mTimerStream, SIGNAL(timeout()), this, SLOT(onTimerStream()) );
    mTimerStream.start(100);
}


Client::~Client()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
        mSocket->deleteLater();
        mSocket = nullptr;
    }
}

QString Client::ip()
{
    if( mSocket && mSocket->isOpen())
    {
        return QHostAddress(mSocket->peerAddress().toIPv4Address()).toString();
    }

    return QString();
}

QJsonObject Client::toJSon(bool isRealtime)
{
    QJsonObject json;

    json["id"] = mId;
    json["ut"] = QString("00:00:00");

    if( !isRealtime ) {
        json["ip"] = mIp;
        json["cid"] = mChannelId;
        json["ua"] = mAgent;
    }

    return json;
}

QString Client::info()
{
    return Tools::json2str(toJSon(false), false);
}

void Client::forceDisconnect()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->setSocketOption(QAbstractSocket::KeepAliveOption, 0);
        mSocket->close();
    }
}


void Client::sendStream(const QByteArray* data )
{
    QMutexLocker locker(&mMutex);

    if( nullptr != data ) {
        mStreamData.append(*data);
        return;
    }

    if( !mStreamData.size() ) {
        return;
    }

    if( !mSocket || !mSocket->isValid()  || !mSocket->isOpen() || !mSocket->isWritable() ) {
        gLog.error(0, QString("Client::sendSocket(): Invalid socket"), COUNTER_CLIENT_SOCKET, -2 );
        return;
    }

    int dataSize  = mStreamData.size();

#if QT_LAST_VERSION
    int maxSize = mSocket->socketOption(QAbstractSocket::SendBufferSizeSocketOption).toInt();

    if( dataSize > maxSize  ) {
        gLog.warning(0, QString("Client::sendSocket(): Streaming data buffer (%1) bigger then SO_SNDBUF (%2). Skipping send...").arg(dataSize).arg(maxSize) );
    }
#endif

    // send data
    qint64 bytesWritten = mSocket->write( mStreamData );

    if( bytesWritten < 0 ) {
        gLog.error(1, QString("Client::sendSocket():  %1, %2")
                   .arg(mSocket->error())
                   .arg(mSocket->errorString()),
                   COUNTER_CLIENT_SOCKET,
                   mSocket->error() );
    } else {
        if( bytesWritten < dataSize ) {
            mStreamData = mStreamData.mid( INT(bytesWritten) );
        } else {
            mStreamData.clear();
        }
    }


}

void Client::clearStream()
{
    mStreamData.clear();
}

void Client::onTimerStream()
{
    sendStream();
    mStreamData.clear();
}


