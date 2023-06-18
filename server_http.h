#ifndef SERVER_HTTP_H
#define SERVER_HTTP_H

#include <QObject>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QUuid>
#include <QJsonObject>

#include "macros.h"

class QTcpSocket;
class QTcpServer;
class QNetworkSession;

class ServerHttp;
class Settings;

//////////////////////////////////////////////////////////////////////////////////
/// Http Request / Response
//////////////////////////////////////////////////////////////////////////////////

class ProtocolHttp
{

public:
    enum Method
    {
        Invalid = 0,
        GET = 1,
        HEAD,
        POST,
        PUT,
        DELETE,
        CONNECT,
        OPTIONS,
        TRACE,
        PATCH
    };

    static const int mMethodMaxName = 7;

protected:
    typedef QMap<QByteArray, Method> MethodsMap;
    static MethodsMap mMethods;

    static QByteArray mHttpVersionString;

    MapBA mCookies;
    MapBA mHeaders;
    MapBA mParams;
    QByteArray mContent;
    int mContentLength = -1;

    struct Status {
        int code = 200;
        QString txt = "OK";
    };

    Status mStatus;
    Method mMethod;
    static bool mIsStatic;
    static bool initStatic();
    void clear();
public:
    QByteArray getHeader(const QByteArray& name);
    bool isSameHeader(const QByteArray& name, const QByteArray &value);
    bool hasHeader(const QByteArray& name){ return mHeaders.contains(QByteArray(name).toLower()); }

    bool hasCookie(const QByteArray& name);
    QByteArray getCookie(const QByteArray& name);
    QByteArray params();
    MapBA paramsMap(){ return mParams; }
    ListBA paramsNames(){ return mParams.keys(); }
};

//////////////////////////////////////////////////////////////////////////////////

class RequestHttp : public ProtocolHttp
{
    friend class ConnectionHttp;

    enum struct ParseStage {
        Begin = 0,
        Headers = 1,
        Body = 3,
        End = 4,
        Error = 4
    };

    ParseStage mParseStage = ParseStage::Begin;
    QByteArray mParseLine;
    int mParseLineLen = 0;

    bool parseBegin();
    bool parsePath( const QByteArray& data );
    bool parseParams( const QByteArray& data );
    void parseCookies(const QByteArray &headerValue);
    bool parseHeader();

    bool parse(const QByteArray& data);

    void clear(){
        ProtocolHttp::clear();
        mParseLine = "";
        mParseStage = ParseStage::Begin;
    }

    QString mPath;

public:
    Method method(){ return mMethod; }

    QByteArray getParameter(const QByteArray& name){ return mParams.value(name); }
    int paramInt(const QByteArray& name){ return mParams.value(name).toInt(); }
    QString paramString(const QByteArray& name){ return mParams.value(name); }
    QString getPath(){ return mPath; }
};

//////////////////////////////////////////////////////////////////////////////////

class ResponseHttp : public ProtocolHttp
{
    friend class ConnectionHttp;

    QByteArray head();

    const QByteArray& content() { return mContent; }

public:
    void clearHeaders(){ mHeaders.clear(); }

    void setCookie(const QByteArray& name, const QVariant& value);
    void setHeader(const QByteArray& name, const QVariant& value){ mHeaders[name] = value.toString().toUtf8(); }
    void setParam(const QByteArray& name, QVariant value = QByteArray()){ mParams[name] = value.toString().toUtf8(); }
    void setStatus(int code, const QString& txt = QString() ){ mStatus.code = code; mStatus.txt = txt;}
    void write(const QByteArray& data){ mContent.append(data); }
    void appendHeader(const QByteArray& name, const QVariant& value);

    void writeJson(const QJsonObject &json);
    void writeData(const QByteArray &data);
    bool writeFile(const QString &path, const QByteArray& fileContent);
    void redirect(const QByteArray& location);
};

//////////////////////////////////////////////////////////////////////////////////
/// Connection
//////////////////////////////////////////////////////////////////////////////////
class SessionHttp
{
    QUuid mUuid;
    QHostAddress mAddr;
    QByteArray mAgent;

public:
    SessionHttp(const QHostAddress& _addr,
                const QByteArray &_agent,
                const QByteArray& _uuid = QByteArray() );

    QByteArray uuid() const { return mUuid.toString(QUuid::WithoutBraces).toLatin1(); }
    QByteArray agent() const { return mAgent; }
    QHostAddress addr() const { return mAddr; }
    bool isValid() const { return !mUuid.isNull(); }

    bool operator= (const SessionHttp& session) {
        return uuid() == session.uuid() && mAddr == session.addr() && mAgent == session.agent() ;
    }

    bool similar(const QHostAddress& _addr, const QByteArray &_agent) const {
        return _addr == mAddr && mAgent == _agent;
    }
};

class ConnectionHttp;
class UserHttp
{
    friend class ConnectionHttp;
    const SessionHttp mSession;

    QList<ConnectionHttp*> mConnections;
    void addRemoveConnection(ConnectionHttp* con, bool isAdd);

public:

    UserHttp(const SessionHttp& _session);
    const SessionHttp& session(){ return mSession; }

    // Overwrite this method to get data when received from socket
    // if returns false - invalid login
    virtual bool onRequest( RequestHttp& , ResponseHttp& )  = 0;

    virtual ~UserHttp();
    virtual void onDisconnect()  { }
    virtual void onError(QAbstractSocket::SocketError)  { }
    virtual void onData(const QByteArray& ) { }
    virtual QString info();

    int connectionsCount(){ return mConnections.count(); }

    virtual QJsonObject toJson();
};

class ConnectionHttp : public QObject
{
    Q_OBJECT

    friend class ServerHttp;

    ServerHttp* mServer = nullptr;
    QTcpSocket* mSocket = nullptr;
    UserHttp* mUser = nullptr;

    RequestHttp mRequest;
    QTcpSocket* socket(){ return mSocket; }

    bool sendToSocket(const QByteArray& data);
public:
    void close();

protected:
    ConnectionHttp(ServerHttp* server, QTcpSocket* socket );
    ~ConnectionHttp();

private slots:
    void onSocketData();
    void onSocketDisconnected();
    void onSocketError(QAbstractSocket::SocketError err);
};


//////////////////////////////////////////////////////////////////////////////////
/// Http Server
//////////////////////////////////////////////////////////////////////////////////

class ServerHttp : public QObject
{
    Q_OBJECT

    friend class ConnectionHttp;

    QTcpServer* mServer = nullptr;

    QList<ConnectionHttp* > mConnections;
    QMap<QByteArray, UserHttp*> mUsers;
    QMap<QByteArray, QByteArray> mBlacklist; // ip Black list, description of ban

    // returns userType: 0-new, 1-existing, 2-similar
    UserHttp* obtainUser(const QByteArray& uuid, const QHostAddress& addr, const QByteArray& agent, int &userType);

protected:
    void SocketDisconnected(ConnectionHttp* con);
public:
    explicit ServerHttp(QObject *parent = nullptr);
    ~ServerHttp();

    bool listen(Settings* settings, const QString &defaultIP);
    static void responseJson(ResponseHttp &response, const QJsonObject &json);
    static void responseData(ResponseHttp &response, const QByteArray &data);

    // Overwrite this method to create
    // inheritted user with own properties
    virtual UserHttp* createNewUser(const SessionHttp& _session) = 0;
    UserHttp* getUser(const QByteArray &uuid);
    bool removeUser(const QByteArray& uuid);

    QString usersInfo();

    bool blPut(const QHostAddress& addr); // put in Blacklist
    bool blRm(const QByteArray &ip); // remove from Blacklist
    bool blIs(const QHostAddress& addr); // is in Blacklist
    bool blIs(const QByteArray& addr); // is in Blacklist
    QList<QByteArray> blacklist(){ return mBlacklist.keys(); }
    bool blSave(const QString& filePath);
    bool blLoad(const QString& filePath);

    QList<UserHttp*> users(){ return mUsers.values(); }

private slots:
    void onNewConnection();

signals:

public slots:
};



class SiteHttp : public QObject
{
private:
    QString mDir;
    bool includeFile(QByteArray &text, const QString& srcPath, int &level);


    QMap<QString, QByteArray> mFatCompessed;
    bool mIsSendCompressed = false;

public:
    SiteHttp(const QString& _dir, bool isSendCompressed);
    QString siteDir(){ return  mDir; }

    virtual QByteArray readFile(const QString& path, bool *isOk = nullptr);

    bool responseFile(const QString &path, ResponseHttp &response);
};

#endif // SERVER_HTTP_H
