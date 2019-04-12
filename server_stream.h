#ifndef SERVER_STREAM_H
#define SERVER_STREAM_H

#include <QObject>
#include <QMap>

class QTcpSocket;
class QTcpServer;
class QNetworkSession;
class ChannelManager;
class Client;

class SocketReader : public QObject
{
    Q_OBJECT

    QTcpSocket* mSocket = nullptr;
    int mMaxRequestSize = 0;
    ChannelManager* mChannelManager = nullptr;
    Client* mClient = nullptr;

    void abort();
    bool isSocketOk();
    QMap<QString, QString> mHeaders;
    bool parseHeader(const QString& line);
    void setHeader(const QString& key, const QString& value){ mHeaders[key.trimmed()] = value.trimmed(); }
    QString headersToString();

    QString createResponse(bool isRefuse);


public:
    SocketReader( ChannelManager* manager, QTcpSocket* socket, int maxRequestSize);
    ~SocketReader();

    QTcpSocket* socket(){ return mSocket; }
    void removeClient(){ mClient = nullptr; }

private slots:
    void readyRead();
    void onDisconnect();
};


class ServerStream : public QObject
{
    Q_OBJECT

    int mMaxRequestSize = 0;
    ChannelManager* mChannelManager = nullptr;
    QTcpServer* mServer = nullptr;

    bool mHasWhitelist = false;
    QMap<QByteArray, QByteArray> mWhitelist;

public:
    ServerStream(ChannelManager* manager, QObject *parent = nullptr);
    bool listen();
    QString networkInterface();

private slots:
    void onNewConnection();

};

#endif // SERVER_STREAM_H
