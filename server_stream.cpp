#include <QNetworkInterface>

#include <QTcpServer>
#include <QTcpSocket>

#include "server_stream.h"
#include "logger.h"
#include "client.h"
#include "settings.h"
#include "channel.h"
#include "channel_manager.h"
#include "tools.h"

ServerStream::ServerStream(ChannelManager *manager, QObject *parent)
    : QObject(parent), mChannelManager(manager)
{

}

bool ServerStream::listen()
{
    mServer = new QTcpServer(this);
    connect( mServer, SIGNAL(newConnection()), this, SLOT(onNewConnection()) );

    QString ip = gStreamConfig.String("host");
    int port = gStreamConfig.Int("port");
    mMaxRequestSize = gStreamConfig.Int("maxRequestSize");
    if( !mMaxRequestSize ) {
        mMaxRequestSize = 16000;
    }

    QHostAddress address;
    if( ip.isEmpty() ) {
        address = QHostAddress::Any;
    }else {
        address = QHostAddress(ip);
    }

    gLog.info(0, QString("Stream server listening on ip: %1:%2").arg(address.toString()).arg(port) );
    return mServer->listen( address, static_cast<quint16>(port) );
}

void ServerStream::onNewConnection()
{
    QTcpSocket* socket = mServer->nextPendingConnection();

    socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    socket->setSocketOption(QAbstractSocket::KeepAliveOption, 1);
    socket->setSocketOption(QAbstractSocket::MulticastLoopbackOption, 0);
    Tools::printSocketOptions(socket);

    gLog.info(1, QString("New connection from %1 ").arg(socket->peerAddress().toString()) );
    gLog.info(2, Tools::printSocketOptions(socket) );
    new SocketReader(mChannelManager, socket, mMaxRequestSize);
}


void SocketReader::abort()
{
    gLog.info(2, QString("Client on channel %1 socket closed").arg(mClient ? mClient->channelId() : -1 ));

    if( mSocket && mSocket->isOpen() ) {
        mSocket->close();
    }

    deleteLater();
}

bool SocketReader::isSocketOk()
{
    return mSocket && mSocket->isValid() && mSocket->isOpen() && mSocket->isWritable();
}


SocketReader::SocketReader(ChannelManager *manager, QTcpSocket *socket, int maxRequestSize)
{
    mChannelManager = manager;
    mMaxRequestSize = maxRequestSize;
    mSocket = socket;
    connect(mSocket, SIGNAL(readyRead()), this, SLOT(readyRead()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnect()));
}

SocketReader::~SocketReader()
{

}

void SocketReader::onDisconnect()
{
    if( !mClient || (mSocket->state() == QAbstractSocket::ClosingState) ) {
        // socket already closed and we dont need to do this
        // it's called by Client::~Client() mSocket->close();
        return;
    }

    disconnect(mSocket, SIGNAL(readyRead()), this, SLOT(readyRead()) );
    disconnect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnect()));

    gLog.info(1, QString("Disconnected from channel %1").arg(mClient->channelId()) );
    mClient->kick();

    deleteLater();
}


void SocketReader::readyRead()
{
    // only first request
    // disconnect( this, SLOT(readyRead()) );

    if( mSocket->bytesAvailable() > mMaxRequestSize ) {
        gLog.error(2, "Http: Wrong request size.");
        abort();
        return;
    }

    QString line = QString::fromUtf8( mSocket->readLine(mMaxRequestSize) );

    if( line.left(3) != "GET") {
        gLog.error(2, "Http: Missing GET.");
        abort();
        return;
    }

    int index = line.indexOf("HTTP", Qt::CaseInsensitive);
    if( index < 0) {
        gLog.error(2, "Http: Missing HTTP.");
        abort();
    }

    bool isInt = false;
    QString path = line.mid(3, index-3).trimmed();
    int channelId = path.replace("/", "").toInt(&isInt);

    // parse header
    mHeaders.clear();
    while( mSocket->bytesAvailable( )) {
        parseHeader(mSocket->readLine());
    }

    QString agent = mHeaders["User-Agent"];

    //// Create new client
    QHostAddress addr( mSocket->peerAddress().toIPv4Address() );
    mClient = mChannelManager->addClient( channelId, addr.toString(), agent, mSocket);


    if( !mClient ) {
        gLog.warning(1, QString("Cannot add client with channel ID: %1, %2").arg(channelId).arg(path));
        mSocket->setSocketOption(QAbstractSocket::KeepAliveOption, 0);
    }else {
        gLog.info(1, "Client added. Responding...");
    }

    bool isRefuse = nullptr == mClient;
    QString response = createResponse(isRefuse);
    mSocket->write(response.toUtf8());

    if( isRefuse ) {
        abort();
    }
    // mSocket->flush();
}

bool SocketReader::parseHeader(const QString &line)
{
    int index = line.indexOf(':');
    if( index < 0 ) {
        return false;
    }

    QString key = line.left(index);
    QString value = line.right(line.length() - index - 1).trimmed();
    mHeaders[key] = value;
    return true;
}

QString SocketReader::headersToString()
{
    QString result;

    QStringList keys = mHeaders.keys();
    foreach(QString key, keys) {
        result.append( QString("%1: %2\r\n").arg(key).arg(mHeaders[key]) );
    }
    return result;
}

QString SocketReader::createResponse(bool isRefuse)
{
    mHeaders.clear();

    if( isRefuse ) {
        setHeader("Connection", "close" );
        return QString( "HTTP/1.0 403 Forbidden\r\n%1\r\n").arg(headersToString());
    }

    setHeader("Content-Type", "application/octet-stream");
    setHeader("Cache-Control", "no-cache");
    setHeader("Connection", "close" );
    return QString( "HTTP/1.0 200 OK\r\n%1\r\n").arg(headersToString());
}

