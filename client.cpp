#include <QTcpSocket>

#include "client.h"
#include "logger.h"


Client::Client( const QString &_ip, const QString& _agent, QTcpSocket *_socket ) :
    mIp(_ip), mAgent(_agent), mSocket(_socket)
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
    mStreamData.append( data );
}

void Client::kick()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
    }
}

void Client::onTimerStream()
{
    if( !mStreamData.size() ) {
        return;
    }

    if( !mSocket || !mSocket->isValid() || !mSocket->isWritable()) {
        mErrorSending = true;
        return;
    }

    mErrorSending = mSocket->write(mStreamData) != mStreamData.size();
    mSocket->flush();

    if( mErrorSending ) {
        gLog.error( QString("Client::onTimerStream():  %1").arg(mSocket->errorString()) );
    };

    mStreamData.clear();
}
