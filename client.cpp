#include <QTcpSocket>
#include <QHostAddress>
#include <QTimer>

#include "tools.h"
#include "client.h"
#include "logger.h"
#include "macros.h"
#include "uptime.h"

int Client::mGlobalId = 10;

Client::Client(int _channelId, const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mChannelId(_channelId), mIp(_ip), mAgent(_agent), mSocket(_socket)
{
    mId = ++ mGlobalId;
    gLog.counterRegister(COUNTER_CLIENT_SOCKET, "Client socket");

    connect( &mTimerStream, SIGNAL(timeout()), this, SLOT(onTimerStream()) );
    mTimerStream.start(100);

    mUpTime = new UpTime(false);
}


Client::~Client()
{
    if( mUpTime ) {
        delete mUpTime;
        mUpTime = nullptr;
    }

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

QJsonObject Client::toJSon(bool isLoadPage, const QString& channelName)
{
    QJsonObject json;

    json["id"] = mId;
    json["ut"] = mUpTime->string();

    if( isLoadPage ) {
        json["ip"] = mIp;
        json["cid"] = mChannelId;
        json["cn"] = channelName;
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

    QByteArray socketData(QString::number(mStreamData.size(), 16).toUtf8());
    socketData.append("\r\n");

    int index = 0;
    int end = socketData.size()  - 1;

    while( index < end ) {

        if ( mSocket->bytesToWrite() > 16384 ) {
            mSocket->waitForBytesWritten( -1 );
        }

        qint64 writeResult = mSocket->write( mStreamData.mid(index) );

        if( writeResult < 0 ) {
            gLog.error(1, QString("Client::sendSocket():  %1, %2")
                       .arg(mSocket->error())
                       .arg(mSocket->errorString()),
                       COUNTER_CLIENT_SOCKET,
                       mSocket->error() );
            break; // interrupt writing into the socket if write error occured
        }

        index += writeResult;
    }

    mStreamData.clear();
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


