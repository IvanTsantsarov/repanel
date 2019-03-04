#include <QTcpServer>
#include <QTcpSocket>
#include <QDateTime>
#include <QUrl>

#include "server_http.h"
#include "logger.h"
#include "tools.h"
#include "macros.h"
#include "settings.h"

#define HTTP_NL "\r\n"

//////////////////////////////////////////////////////////////////////////////////
/// Connection
//////////////////////////////////////////////////////////////////////////////////
QByteArray ProtocolHttp::mHttpVersionString;

ProtocolHttp::MethodsMap ProtocolHttp::mMethods;

bool ProtocolHttp::mIsStatic = ProtocolHttp::initStatic();

bool ProtocolHttp::initStatic()
{
    char httpStr[5] = { 'H','T','T','P','/' };
    mHttpVersionString  = QByteArray(httpStr, sizeof(httpStr));

    ProtocolHttp::MethodsMap methods;

    mMethods["GET"]= Method::GET;
    mMethods["HEAD"]= Method::HEAD;
    mMethods["POST"]= Method::POST;
    mMethods["PUT"]= Method::PUT;
    mMethods["DELETE"]= Method::DELETE;
    mMethods["CONNECT"]= Method::CONNECT;
    mMethods["OPTIONS"]= Method::OPTIONS;
    mMethods["TRACE"]= Method::TRACE;
    mMethods["PATCH"]= Method::PATCH;

    return  true;
}

QByteArray ProtocolHttp::getHeader(const QByteArray &name)
{
    return mHeaders.value( name, mHeaders.value(QByteArray(name).toLower()).toLower() );
}

bool ProtocolHttp::isSameHeader(const QByteArray &name, const QByteArray& value)
{
    return 0 == QString::compare( getHeader(name).toLower(), value.toLower() );
}

ConnectionHttp::ConnectionHttp(ServerHttp *server, QTcpSocket *socket, ConnectionHandlerHttp* handler)
{
    mServer = server;
    mSocket = socket;
    mHandler = handler;

    connect(mSocket, SIGNAL(readyRead()), this, SLOT(onSocketData()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onSocketDisconnected()));
    connect(mSocket, SLOT(error(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );
}

void ConnectionHttp::onSocketData()
{
    QByteArray data = mSocket->readAll();
    mHandler->onData(data);

    // gLog.print(data); // trash

    if( mRequest.parse(data) )
    {
        ResponseHttp response;

        // copy conection request
        if( mRequest.isSameHeader("Connection", "close")) {
            response.setHeader("Connection", "close");
        }

        mHandler->onRequest(mRequest, response);

        sendToSocket( response.head() );
        sendToSocket( response.content() );

        mRequest.clear();
    } else {
        gLog.error(2, STR1("ConnectionHttp:Parsing request %1:\n", QString::fromUtf8(data)));
    }
}


bool ConnectionHttp::sendToSocket(const QByteArray& data)
{

    int index = 0;
    int end = data.size() - 1;

    while( index < end ) {

        if ( mSocket->bytesToWrite() > 16384 ) {
            mSocket->waitForBytesWritten( -1 );
        }

        qint64 writeResult = mSocket->write( data.mid(index) );

        if( writeResult < 0 ) {
            return false;
        }

        index += writeResult;
    }

    return true;
}

void ConnectionHttp::onSocketDisconnected()
{
    disconnect(mSocket, SIGNAL(readyRead()), this, SLOT(onSocketData()) );
    disconnect(mSocket, SIGNAL(disconnected()), this, SLOT(onSocketDisconnected()));
    disconnect(mSocket, SLOT(error(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );

    mHandler->onDisconnect();

    mServer->SocketDisconnected(this);
}

void ConnectionHttp::onSocketError(QAbstractSocket::SocketError err)
{
    gLog.error(2, STR1("ConnectionHttp::onSocketError(): %1", mSocket->errorString()) );
    mHandler->onError(err);
}

//////////////////////////////////////////////////////////////////////////////////
/// Server
//////////////////////////////////////////////////////////////////////////////////


ServerHttp::ServerHttp(QObject *parent) : QObject(parent)
{

}

ServerHttp::~ServerHttp()
{
    foreach( ConnectionHttp* con, mConnections) {
        mConnections.removeOne(con);
        con->deleteLater();
    }

    mConnections.clear();
}

void ServerHttp::listen(Settings *settings, ConnectionHandlerHttp *handler)
{
    Q_ASSERT(handler);
    Q_ASSERT(settings);

    mConnectionHandler = handler;

    mServer = new QTcpServer(this);
    connect( mServer, SIGNAL(newConnection()), this, SLOT(onNewConnection()) );

    QHostAddress addr = QHostAddress(settings->String("ip"));
    int port = settings->Int("port");

    if( addr.isNull() ) {
        addr = QHostAddress::Any;
    }

    if( port <= 0 ) {
        port = 80;
    }

    gLog.info(0, QString("Http server listening on ip: %1:%2").arg(addr.toString()).arg(port) );
    mServer->listen( addr, static_cast<quint16>(port) );
}


void ServerHttp::onNewConnection()
{
    QTcpSocket* socket = mServer->nextPendingConnection();
    Tools::printSocketOptions(socket);

    gLog.info(1, STR1("New HTTP connection from %1 ", socket->peerAddress().toString()) );
    gLog.info(2, Tools::printSocketOptions(socket) );

    /// TODO: Create new connection handler for each connection
    // to store individual for admins data like channel info and status changed, etc
    mConnections.append( new ConnectionHttp(this, socket, mConnectionHandler) );
}

void ServerHttp::SocketDisconnected(ConnectionHttp *con)
{
    gLog.info(1, STR1("HTTP disconnected from %1 ", con->socket()->peerAddress().toString()) );
    mConnections.removeOne(con);
    con->deleteLater();
}

bool RequestHttp::parseBegin()
{
    int index = 0;
    char methodName[mMethodMaxName] = {0};

    // parse method
    while( index < mParseLineLen && index < mMethodMaxName ) {
        char ch = mParseLine[index];

        if( isspace(ch) ) {
            break;
        }

        methodName[index++] = ch;
    }

    mMethod = mMethods.value(methodName, Method::Invalid);

    if( Method::Invalid == mMethod ) {
        return false;
    }

    // find begining of the path
    bool isRootSlash = false;
    while( index < mParseLineLen ) {
        if( '/' == mParseLine[index++] ) {
            isRootSlash = true;
            index --;
            break;
        }
    }

    if( !isRootSlash ) {
        return false;
    }

    // find end of the path
    int pathStart = index;

    bool isPathEnd = false;
    while( index < mParseLineLen ) {
        if( ' ' == mParseLine[index++] ) {
            isPathEnd = true;
            break;
        }
    }

    if( !isPathEnd ) {
        return false;
    }


    if( !parsePath(mParseLine.mid(pathStart, index - pathStart - 1)) ) {
        return false;
    }

    return mParseLine.indexOf(mHttpVersionString, index) >= 0;
}

bool RequestHttp::parsePath(const QByteArray &data)
{
    ListBA path = data.split('?');
    mPath = path.first();

    if( path.size() == 1 ) {
        return true;
    }

    parseParams(path[1]);

    return true;
}

bool RequestHttp::parseParams(const QByteArray &data)
{
    ListBA params = data.split('&');

    foreach(QByteArray str, params) {

         ListBA couple = str.split('=');

         if( couple.count() > 1 ) {
             // Parameters should be never encoded twice!!
             mParams[couple[0]] = QUrl::fromPercentEncoding(couple[1]).toUtf8();
         }
    }

    return true;
}

bool RequestHttp::parseHeader()
{
    int index = mParseLine.indexOf(':');

    if( index < 0 ) {
        return false;
    }

    QByteArray name, value;

    name = QString::fromUtf8( mParseLine.left(index) ).trimmed().toUtf8().toLower();
    value = QString::fromUtf8( mParseLine.mid(index+1) ).trimmed().toUtf8().toLower();

    mHeaders[name] = value;

    return true;
}

bool RequestHttp::parse(const QByteArray &data)
{
    int dataSize = data.size();

    int index = 0;
    bool isLineBreak = false;

    if( ParseStage::Body > mParseStage ) {
        while(index < dataSize) {
            char ch = data[index++];

            if( ch == '\n') {

                if( ParseStage::Headers == mParseStage && mParseLine.isEmpty() ) {
                    // second line brake means begin of the body
                    mParseStage = ParseStage::Body;
                    mContentLength = getHeader("Content-length").toInt();
                    break;
                }

                isLineBreak = true;
            } else {
                isLineBreak = false;
            }

            if( isprint(ch)) {
                mParseLine.append(ch);
            }

            if( !isLineBreak) {
                continue;
            }

            mParseLineLen = mParseLine.length();

            switch( mParseStage ) {
            case ParseStage::Begin:
                if(!parseBegin()) {
                    mParseStage = ParseStage::Error;
                    break;
                }
                mParseStage = ParseStage::Headers;
                break;
            case ParseStage::Headers:
                if(!parseHeader()) {
                    mParseStage = ParseStage::Error;
                    break;
                }
                break;
            case ParseStage::Error:
                return false;
            }

            mParseLine.clear();
        }
    }


    if( ParseStage::Body == mParseStage ) {

        mContent.append(data.mid(index));

        if( mContentLength > 0 && mContent.size() < mContentLength ) {
            return false;
        }

        // parameters is in body (content)
        QString contentType = getHeader("Content-type");
        if( contentType.startsWith("application/x-www-form-urlencoded")  ) {
            parseParams(mContent);
        }

        mParseStage = ParseStage::End;
        return true;
    }


    return false;
}


QByteArray ResponseHttp::head()
{
    // Make HTTP head
    // 1.0 vs 1.1 keeps connection open by default
    QString result = STR3("%1 %2 %3\n", QString::fromUtf8(mHttpVersionString) + "1.1", mStatus.code, mStatus.txt );

    // Fill some headers necessary
    if( !mHeaders.contains("Content-Length") ) {
        setHeader("Content-length", mContent.size() );
    }

    // setHeader("Server", "Repanel" );
    // setHeader("Date", QDateTime::currentDateTime().toString() );

    // Pack headers
    ListBA keys = mHeaders.keys();
    foreach( QByteArray key, keys ) {
        result.append( key );
        result.append( ':' );
        result.append( mHeaders.value(key) );
        result.append( HTTP_NL );
    }

    result.append(HTTP_NL);

    return result.toUtf8();
}



