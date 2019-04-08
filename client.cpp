#include <QTcpSocket>
#include <QHostAddress>
#include <QTimer>

#include "tools.h"
#include "client.h"
#include "logger.h"
#include "macros.h"
#include "uptime.h"

int Client::mGlobalId = 10;
qint64 Client::mSocketBytesWait = 0;

Client::Client(int _channelId, const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mChannelId(_channelId), mIp(_ip), mAgent(_agent), mSocket(_socket)
{
    mId = ++ mGlobalId;
    gLog.counterRegister(COUNTER_CLIENT_SOCKET, "Client socket");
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

void Client::initStatic(qint64 waitBytes)
{
    mSocketBytesWait = waitBytes;
    gLog.info(0, STR1("Client::initStatic(): waitBytes set to %1", mSocketBytesWait) );
}

void Client::sendStream(const QByteArray& data )
{
    if( mIsSocketDisconnected || !data.size() ) {
        return;
    }

    if( !mSocket || !mSocket->isValid()  || !mSocket->isOpen() || !mSocket->isWritable() ) {
        gLog.error(0, QString("Client::sendSocket(): Invalid socket"), COUNTER_CLIENT_SOCKET, -2 );
        return;
    }

    int index = 0;
    int end = data.size()  - 1;
    int iteration = 0;

    while( index < end ) {

        qint64 bytesToWrite = mSocket->bytesToWrite();

        if ( (bytesToWrite + data.size()) > mSocketBytesWait ) {
            gLog.warning(0, STR1("Client::sendStream(): wating to write %1 bytes", bytesToWrite) );
            mSocket->waitForBytesWritten( -1 );
        }

        qint64 writeResult = mSocket->write( data.mid(index) );

        if( writeResult < 0 ) {
            gLog.error(1, QString("Client::sendStream() %3:  %1, %2 ")
                       .arg(mSocket->error())
                       .arg(mSocket->errorString())
                       .arg(iteration),
                       COUNTER_CLIENT_SOCKET,
                       mSocket->error() );
            break; // interrupt writing into the socket if write error occured
        }

        index += writeResult;
        iteration ++;
    }
}




void Client::socketDisconnected()
{
    gLog.info(1, STR1( "Client %1 nows that socket is disconnected", mIp));
    mIsSocketDisconnected = true;
}
