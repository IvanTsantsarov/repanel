#include <QTcpSocket>

#include "client.h"
#include "logger.h"


void Client::sendSocket(const QByteArray &data)
{
    if( !data.size() ) {
        return;
    }

    if( !mSocket ) {
        mErrorSending = true;
        return;
    }

    mSocket->write(data);
    // mErrorSending = mSocket->write(data) != data.size();
    //mSocket->flush();

    if( mSocket->error() ) {
        gLog.error( QString("Client::sendSocket():  %1, %2").arg(mSocket->error()).arg(mSocket->errorString()) );
    };

}

Client::Client(int _channelId, const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mChannelId(_channelId), mIp(_ip), mAgent(_agent), mSocket(_socket)
{
    connect( &mTimerStream, SIGNAL(timeout()), this, SLOT(onTimerStream()) );
    mTimerStream.start(10);
}

Client::~Client()
{
    kick();
}

#include <QCoreApplication>

void Client::sendStream(const QByteArray &data)
{
    // mStreamData.append( data );
    sendSocket(data);
}

void Client::kick()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
    }
}

void Client::onTimerStream()
{
    mStreamData.clear();
}
