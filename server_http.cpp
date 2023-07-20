#include <QTcpServer>
#include <QTcpSocket>
#include <QDateTime>
#include <QUrl>
#include <QFileInfo>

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

void ProtocolHttp::clear()
{
    mContentLength = -1;
    mCookies.clear();
    mHeaders.clear();
    mParams.clear();
    mContent.clear();
    mStatus = Status();
}


QByteArray ProtocolHttp::getHeader(const QByteArray &name)
{
    return mHeaders.value( name, mHeaders.value(QByteArray(name).toLower()).toLower() );
}

bool ProtocolHttp::isSameHeader(const QByteArray &name, const QByteArray& value)
{
    return 0 == QString::compare( getHeader(name).toLower(), value.toLower() );
}

bool ProtocolHttp::hasCookie(const QByteArray &name)
{
    return mCookies.contains(name);
}

QByteArray ProtocolHttp::getCookie(const QByteArray &name)
{
    return mCookies.value(name);
}

QByteArray ProtocolHttp::params()
{
    QByteArray result;

    if( mParams.count()) {
        result.append('?');
    }

    bool isFirst = true;
    ListBA keys = mParams.keys();
    foreach( QByteArray key, keys ) {

        if( isFirst ) {
            isFirst = false;
        } else {
            result.append('&');
        }

        QByteArray value = mParams.value(key);
        result.append(key);

        if( !value.isEmpty() ) {
            result.append('=');
            result.append(QUrl::toPercentEncoding(value));  // percentage codding here
        }
    }

    return result;
}

ConnectionHttp::ConnectionHttp(ServerHttp *server, QTcpSocket *socket)
{
    Q_ASSERT(server);
    Q_ASSERT(socket);

    mServer = server;
    mSocket = socket;

    connect(mSocket, SIGNAL(readyRead()), this, SLOT(onSocketData()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onSocketDisconnected()));

#ifdef QT_OLD
   connect(mSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );
#else
    connect(mSocket, SIGNAL(errorOccurred(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );
#endif
}

void ConnectionHttp::onSocketData()
{
    QByteArray data = mSocket->readAll();

    if( mUser ) {
        mUser->onData(data);
    }

    // gLog.print(data); // trash

    if( mRequest.parse(data) )
    {
        ResponseHttp response;

        if( nullptr == mUser ) {

            QByteArray uuid = mRequest.getCookie("uuid");
            QByteArray agent = mRequest.getHeader("User-Agent");
            QHostAddress addr = mSocket->peerAddress();
            SessionHttp session(addr, agent, uuid);

            int userType;
            mUser = mServer->obtainUser(uuid, addr, agent, userType);
            if( !userType ) {
                mUser->addRemoveConnection(this, true);
            }

            if( !mUser) {
                response.setStatus(403, "Session invalid");
            } else {
                uuid = mUser->session().uuid();
                response.setCookie("uuid", uuid);
            }
        }

        // copy conection request
        if( mRequest.isSameHeader("Connection", "close")) {
            response.setHeader("Connection", "close");
        };

        // if onRequest returns false
        // close the connection after response
        bool isDisconnect = (nullptr == mUser) || !mUser->onRequest(mRequest, response);

        sendToSocket( response.head() );
        sendToSocket( response.content() );

        mRequest.clear();

        if( isDisconnect) {
            gLog.info(2, "ConnectionHttp closed by onRequest" );
            mSocket->close();

            if( mUser ) {
                mServer->removeUser(mUser->session().uuid());
            }
        }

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

void ConnectionHttp::close()
{
    if( mSocket ) {
        mSocket->close();
    }
}

ConnectionHttp::~ConnectionHttp()
{
}

void ConnectionHttp::onSocketDisconnected()
{
    disconnect(mSocket, SIGNAL(readyRead()), this, SLOT(onSocketData()) );
    disconnect(mSocket, SIGNAL(disconnected()), this, SLOT(onSocketDisconnected()));

#ifdef QT_OLD
    disconnect(mSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );
#else
    disconnect(mSocket, SIGNAL(errorOccurred(QAbstractSocket::SocketError)), this, SLOT(onSocketError(QAbstractSocket::SocketError)) );
#endif


    mServer->SocketDisconnected(this);

    if( mUser ) {
        mUser->addRemoveConnection(this, false);
        mUser = nullptr;
    }
}

void ConnectionHttp::onSocketError(QAbstractSocket::SocketError err)
{
    gLog.error(2, STR1("ConnectionHttp::onSocketError(): %1", mSocket->errorString()) );

    if( mUser ) {
        mUser->onError(err);
    }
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

bool ServerHttp::listen(Settings *settings)
{
    Q_ASSERT(settings);

    mServer = new QTcpServer(this);
    connect( mServer, SIGNAL(newConnection()), this, SLOT(onNewConnection()) );

   QHostAddress addr = QHostAddress(settings->String("host"));
   int port = settings->Int("port");

   if( addr.isNull() ) {
       addr = QHostAddress::Any;
   }

   if( port <= 0 ) {
       port = 80;
   }

   gLog.info(0, QString("Http server listening on ip: %1:%2").arg(addr.toString()).arg(port) );
   return mServer->listen( addr, static_cast<quint16>(port) );
}

UserHttp *ServerHttp::getUser(const QByteArray& uuid)
{
    return mUsers.value(uuid, nullptr);
}

bool ServerHttp::removeUser(const QByteArray& uuid)
{
    UserHttp* u = getUser(uuid);
    if( !u) {
        return false;
    }

    mUsers.remove(uuid);
    delete u; /// HERE CAN CRASH /// TODO
    return true;
}

QString ServerHttp::usersInfo()
{
    QString info(STR1("Web users (%1)\n", mUsers.count()));

    foreach( UserHttp* user, mUsers) {
        info.append(user->info());
    }

    return info;
}

bool ServerHttp::blPut(const QHostAddress &addr)
{
    QByteArray ip = QHostAddress( addr.toIPv4Address() ).toString().toUtf8();
    if( mBlacklist.contains(ip)) {
        return false;
    }
    return true;
}

bool ServerHttp::blIs(const QHostAddress &addr)
{
    QByteArray ip = QHostAddress( addr.toIPv4Address() ).toString().toUtf8();
    return mBlacklist.contains(ip);
}

bool ServerHttp::blIs(const QByteArray &addr)
{
    return mBlacklist.contains(addr);
}


bool ServerHttp::blRm(const QByteArray &ip)
{
    if( !mBlacklist.contains(ip)) {
        return false;
    }

    mBlacklist.remove(ip);
    return true;
}


bool ServerHttp::blSave(const QString &filePath)
{
    return Tools::saveBaMap(mBlacklist, filePath);
}

bool ServerHttp::blLoad(const QString &filePath)
{
    mBlacklist.clear();
    return Tools::loadBaMap(mBlacklist, filePath);
}

UserHttp* ServerHttp::obtainUser(const QByteArray &uuid,
                                 const QHostAddress &addr,
                                 const QByteArray &agent, int& userType)
{
    UserHttp* user = nullptr;

    if( mUsers.contains(uuid) ) {
        gLog.info(2, STR1("Obtain USER EXISTS: %1", QString::fromUtf8(uuid)) );
        user = mUsers.value(uuid);
        userType = 1;
    } else {

        // try to find with the same properties
        foreach( UserHttp* u, mUsers ) {
            if( u->session().similar(addr, agent) ) {
                gLog.info(2, STR1("Obtain USER SIMILAR: %1", QString::fromUtf8(uuid)) );
                userType = 2;
                return u;
            }
        }

        // User not found - create new one
        user = createNewUser(SessionHttp(addr, agent));
        mUsers.insert( uuid, user );
        userType = 0;

        gLog.info(1, STR1("Obtain USER NEW: %1", QString::fromUtf8(uuid)) );
    }

    // if user not existing - must close session
    return user;
}


void ServerHttp::onNewConnection()
{
    QTcpSocket* socket = mServer->nextPendingConnection();
    mConnections.append( new ConnectionHttp(this, socket));

    gLog.info(2, STR2("New HTTP con from %1 (%2)",
                      socket->peerAddress().toString(),
                      mConnections.count()) );

    gLog.debug(3, Tools::printSocketOptions(socket) );
}


void ServerHttp::SocketDisconnected(ConnectionHttp *con)
{
    mConnections.removeOne(con);

    gLog.info(2, STR2("HTTP discon from %1 (%2)",
                      con->socket()->peerAddress().toString(),
                      mConnections.count()) );

    con->deleteLater();
}

void ResponseHttp::writeJson(const QJsonObject &json)
{
    QByteArray ba = Tools::json2utf8(json);
    setHeader("Content-Type", "application/json; charset=utf-8");
    setHeader("Content-Length", ba.size());
    write(ba);
}

void ResponseHttp::writeData(const QByteArray &data)
{
    setHeader("Content-Type", "application/octet-stream");
    setHeader("Content-Length", data.size());
    write(data);
}

bool ResponseHttp::writeFile(const QString &path, const QByteArray& fileContent)
{
    QFileInfo fi(path);
    QString ext = fi.suffix().toLower();

    QString contentType;

    if( !ext.compare("html", Qt::CaseInsensitive) ) {
        contentType = "text/html";
    } else if( !ext.compare("js", Qt::CaseInsensitive) ) {
        contentType = "application/javascript";
    } else if( !ext.compare("css", Qt::CaseInsensitive) ) {
        contentType = "text/css";
    } else if( !ext.compare("jpg", Qt::CaseInsensitive) ||
               ext.compare("jpeg", Qt::CaseInsensitive) ) {
        contentType = "image/jpg";
    } else if( !ext.compare("png", Qt::CaseInsensitive)) {
        contentType = "image/png";
    } else if( !ext.compare("ico", Qt::CaseInsensitive)) {
        contentType = "image/ico";
    } else {
        gLog.warning(0, QString("Site:Not supported file extension for Content-type:").arg(ext) );
        setStatus(415, "File format not supported");
    }

    setHeader("Content-Type", contentType.toUtf8());

    write(fileContent);
    write("\r\n");

    setStatus(200, "OK");

    return true;
}

void ResponseHttp::redirect(const QByteArray &location)
{
    QByteArray path = location;

    if( mParams.count() )
        path.append(params());

    setStatus(301, "Moved Permanently");
    setHeader("Location", path);
    setHeader("Clear-Site-Data", "*" );
    setHeader("Cache-Control","no-store, no-cache, must-revalidate" );
    setHeader("Expires", "Thu, 01 Jan 1970 00:00:00 GMT" );
}


//////////////////////////////////////////////////////////////////////////////////
/// Request
//////////////////////////////////////////////////////////////////////////////////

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

    if( mPath.isEmpty()) {
        mPath = "/";
    }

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
             // Parameters should be never encoded twice like this!!
             // Fix it!! TODO
             mParams[couple[0]] = QUrl::fromPercentEncoding(  QUrl::fromPercentEncoding(couple[1]).toUtf8() ).toUtf8();
         } else {
             mParams[couple[0]] = "";
         }
    }

    return true;
}

void RequestHttp::parseCookies(const QByteArray& headerValue)
{
    QList<QByteArray> list = headerValue.split(';');
    foreach( QByteArray cookie, list) {
        QList<QByteArray> couple = cookie.split('=');

        if( couple.count() < 1) {
            continue;
        }

        mCookies[couple[0].trimmed()] =
                couple.count() > 1 ? couple[1].trimmed() : "";
    }
}

bool RequestHttp::parseHeader()
{
    int index = mParseLine.indexOf(':');

    if( index < 0 ) {
        return false;
    }

    QByteArray name, value;

    name = mParseLine.left(index).trimmed().toLower();
    value = mParseLine.mid(index+1).trimmed().toLower();

    if( name.toLower() == "cookie" ) {
        parseCookies(value);
    } else {
        mHeaders[name] = value;
    }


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
            default: break;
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

//////////////////////////////////////////////////////////////////////////////////
/// Response
//////////////////////////////////////////////////////////////////////////////////

QByteArray ResponseHttp::head()
{
    // Make HTTP head
    // 1.0 vs 1.1 keeps connection open by default
    QString result = STR3("%1 %2 %3\n", QString::fromUtf8(mHttpVersionString) + "1.1", mStatus.code, mStatus.txt );

    // Fill some headers necessary
    if( !hasHeader("Content-Length") ) {
        setHeader("Content-Length", mContent.size() );
    }

    // setHeader("Server", "Repanel" );
    // setHeader("Date", QDateTime::currentDateTime().toString() );

    // Add cookies
    QByteArray cookies;
    ListBA keys = mCookies.keys();
    bool hasFirst = false;
    foreach( QByteArray key, keys ) {

        if( hasFirst ) {
            result.append( ';' );
        }

        cookies.append( key );
        cookies.append( '=' );
        cookies.append( mCookies.value(key) );
        hasFirst = true;
    }

    // append cookies header
    setHeader("Set-Cookie", cookies );

    // Pack headers
    keys = mHeaders.keys();
    foreach( QByteArray key, keys ) {
        result.append( key );
        result.append( ':' );
        result.append( mHeaders.value(key) );
        result.append( HTTP_NL );
    }


    result.append(HTTP_NL);

    return result.toUtf8();
}

void ResponseHttp::setCookie(const QByteArray &name, const QVariant &value)
{
    mCookies.insert(name, value.toString().toUtf8());
}

void ResponseHttp::appendHeader(const QByteArray &name, const QVariant &value)
{
    if( !mHeaders.contains(name) ) {
        setHeader(name, value);
        return;
    }

    QByteArray newValue = mHeaders.value(name);
    newValue.append(',');
    newValue.append(value.toString().toUtf8());
    setHeader(name, newValue);
}


void UserHttp::addRemoveConnection(ConnectionHttp *con, bool isAdd)
{
    if( isAdd ) {
        mConnections.append(con);
    } else {
        mConnections.removeOne(con);
    }
}

UserHttp::UserHttp(const SessionHttp &_session) :
    mSession(_session)
{
    foreach( ConnectionHttp* con, mConnections) {
        con->close();
    }
}

UserHttp::~UserHttp()
{
}

QString UserHttp::info()
{
    QString infoStr;
    infoStr.append( STR1("Id:%1\n", QString::fromUtf8(session().uuid())) );
    infoStr.append( STR1("Ip:%1\n", QHostAddress(session().addr().toIPv4Address()).toString()) );
    infoStr.append( STR1("Agent:%1\n", QString::fromUtf8(session().agent())) );
    infoStr.append( STR1("Connections:%1\n\n", connectionsCount()) );
    return infoStr;
}

QJsonObject UserHttp::toJson()
{
    QJsonObject json;
    json["uuid"] = QString::fromUtf8(session().uuid());
    json["agent"] = QString::fromUtf8(session().agent());
    return json;
}


//////////////////////////////////////////////////////////////////////////////////
/// Site
//////////////////////////////////////////////////////////////////////////////////

SiteHttp::SiteHttp(const QString &_dir, bool isSendCompressed) :
    mDir(_dir),
    mIsSendCompressed( isSendCompressed)
{

}

bool SiteHttp::responseFile(const QString &path, ResponseHttp &response)
{
    bool isOk = false;
    QByteArray fileContent = readFile(path, &isOk);
    if( !isOk ) {
        gLog.error(0, QString("Site:File from panel site not exists: %1").arg(path));
        response.redirect("/404.html");
        return false;
    }

    QFileInfo fi(path);

    if( fi.suffix().toLower() == "html" ) {
        int level = 0;
        includeFile(fileContent, path, level);
    }

    if( !mIsSendCompressed ) {
        response.writeFile(path, fileContent);
        return true;
    }

    // return compressed file
    QByteArray compressedContent;
    if( mFatCompessed.contains(path)) {
        compressedContent = mFatCompessed.value(path);
    }else {
        compressedContent = qCompress(fileContent);
    }

    response.writeFile(path, compressedContent);

    // TODO: qCompress not copatible with Content-Encoding currently
    response.appendHeader("Content-Encoding", "deflate");
    return true;
}

bool SiteHttp::includeFile(QByteArray& text, const QString& srcPath , int &level)
{
    int index = text.indexOf("<?");

    if( level > 4 ) {
        gLog.debug(1, QString("ERROR:Include nesting level %1 > 4 in %2").arg(level).arg(srcPath) );
        return false;
    }

    level++;

    while( index >= 0) {
        int start = index + 2;
        int end = text.indexOf("?>", start);

        if( end < 0) {
            gLog.error(1, QString("ERROR:Include missing ?> ending sequence in %1").arg(srcPath) );
            return false;
        }
        int len = end - start;
        QByteArray name = text.mid(start, len);

        if( name.length() > 100 ) {
            gLog.error(1, QString("ERROR:Included file name too long in %1").arg(srcPath));
            return false;
        }

        QString path = QString("/%1").arg(QString::fromUtf8(name));
        QByteArray content = readFile(path);
        if( !content.isEmpty() ) {
            includeFile(content, path, level);
            text.replace(start - 2, len + 4, content);
        }else {
            gLog.error(1, QString("ERROR:Opening included file: %1 in %2").arg(path).arg(srcPath));
        }

        index = text.indexOf("<?", start + len);
    }

    return true;
}

QByteArray SiteHttp::readFile(const QString &path, bool* isOk )
{
    QString endPath = QString("%1%2").arg(mDir).arg(path);
    return Tools::fileReadAll(endPath, isOk);
}

SessionHttp::SessionHttp(const QHostAddress &_addr,
                         const QByteArray &_agent,
                         const QByteArray &_uuid)
{
    mAddr = _addr;
    mAgent = _agent;

    if( _uuid.isEmpty() ) {
        mUuid = QUuid::createUuid();
    } else {
#ifdef QT_OLD
    mUuid = _uuid;
#else
    mUuid = QUuid::fromString(_uuid);
#endif
    }
}
