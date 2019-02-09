#include <QTcpSocket>

#include "client.h"


Client::Client( const QString &_ip, const QString& _agent, QTcpSocket *_socket )
    : mIp(_ip), mAgent(_agent), mSocket(_socket)
{
}

Client::~Client()
{
    kick();
}

bool Client::sendStream(const QByteArray &data)
{
    if( !mSocket || !mSocket->isValid() || !mSocket->isWritable()) {
        mErrorSending = true;
        return false;
    }

    mErrorSending = mSocket->write(data) != data.size();
    return mErrorSending;
}

void Client::kick()
{
    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
    }
}
