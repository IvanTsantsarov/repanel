#include <QTcpSocket>

#include "client.h"
#include "logger.h"

int Client::mGlobalId = 10;

Client::Client(int _channelId, const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mChannelId(_channelId), mIp(_ip), mAgent(_agent), mSocket(_socket)
{
    mId = ++ mGlobalId;
    gLog.counterRegister(COUNTER_CLIENT_SOCKET, "Client socket");
}


void Client::sendSocket(const QByteArray &data)
{
    if( !data.size() ) {
        return;
    }

    if( !mSocket || !mSocket->isValid() || !mSocket->isWritable() ) {
        gLog.error(0, QString("Client::sendSocket(): Invalid socket"), COUNTER_CLIENT_SOCKET, -2 );
        return;
    }

    int dataSize  = data.size();
    int maxSize = mSocket->socketOption(QAbstractSocket::SendBufferSizeSocketOption).toInt();

    if( dataSize > maxSize  ) {
        gLog.error(0, QString("Client::sendSocket(): Streaming data buffer (%1) bigger then SO_SNDBUF (%2). Skipping send...").arg(dataSize).arg(maxSize) );
        return;
    }

    // send data
    qint64 byteWritten = mSocket->write(data);

    //mSocket->flush();

    if( byteWritten != dataSize ) {
        gLog.error(0, QString("Client::sendSocket(): Data written (%1) not equal to buffer data (2)").arg(byteWritten).arg(dataSize) );
    }

    if( mSocket->error() ) {
        gLog.error(1, QString("Client::sendSocket():  %1, %2").arg(mSocket->error()).arg(mSocket->errorString()), COUNTER_CLIENT_SOCKET, mSocket->error() );
    };
}


Client::~Client()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
        mSocket->deleteLater();
        mSocket = nullptr;
    }
}

void Client::toJSon(QTextStream &ts)
{
    ts << "{id:" << mId << ",channelId:" << mChannelId << ",ip:" << mIp << ",agent:" << mAgent << "}";
}

QString Client::info()
{
    QString json;
    QTextStream ts(&json);
    toJSon(ts);
    json.replace(',', '\n');
    json.replace("{", "");
    json.replace("}", "");
    return json;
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
