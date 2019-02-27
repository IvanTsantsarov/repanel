#include <QTcpSocket>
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
}


void Client::sendSocket(const QByteArray &data)
{
    mMutex.lock();

    if( !data.size() ) {
        mMutex.unlock();
        return;
    }

    if( !mSocket || !mSocket->isValid() || !mSocket->isWritable() ) {
        gLog.error(0, QString("Client::sendSocket(): Invalid socket"), COUNTER_CLIENT_SOCKET, -2 );
        mMutex.unlock();
        return;
    }

    int dataSize  = data.size();

#if QT_LAST_VERSION
    int maxSize = mSocket->socketOption(QAbstractSocket::SendBufferSizeSocketOption).toInt();

    if( dataSize > maxSize  ) {
        gLog.warning(0, QString("Client::sendSocket(): Streaming data buffer (%1) bigger then SO_SNDBUF (%2). Skipping send...").arg(dataSize).arg(maxSize) );
    }
#endif

    // send data
    qint64 byteWritten = mSocket->write(data);

    //mSocket->flush();

    if( byteWritten != dataSize ) {
        gLog.error(0, QString("Client::sendSocket(): Data written (%1) not equal to buffer data (2)").arg(byteWritten).arg(dataSize) );
    }

    if( mSocket->error() ) {
        gLog.error(1, QString("Client::sendSocket():  %1, %2").arg(mSocket->error()).arg(mSocket->errorString()), COUNTER_CLIENT_SOCKET, mSocket->error() );
    };

    mMutex.unlock();
}


Client::~Client()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
        mSocket->deleteLater();
        mSocket = nullptr;
    }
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


void Client::setBuffered(bool is)
{
    mIsBuffered = is;

    gLog.info( 1, QString("Client buffer is %1").arg(is? "ON" : "OFF") );

    if( is ) {
        connect( &mTimerStream, SIGNAL(timeout()), this, SLOT(onTimerStream()) );
        mTimerStream.start(100);
    } else {
        mTimerStream.stop();
        disconnect(&mTimerStream, SIGNAL(timeout()), this, SLOT(onTimerStream()));
        mStreamData.clear();
    }
}
void Client::sendStream(const QByteArray &data)
{
    if( mIsBuffered ) {
        mStreamData.append( data );
    }else {
        sendSocket(data);
    }
}

void Client::onTimerStream()
{
    sendSocket(mStreamData);
    mStreamData.clear();
}
