#ifndef CLIENT_H
#define CLIENT_H

#include <QTimer>
#include <QObject>
#include <QJsonObject>
#include <QString>
#include <QMutex>

class QTcpSocket;
class UpTime;
class SocketReader;

class Client : public QObject
{
    Q_OBJECT

    static int mGlobalId;

    int mId = -1;
    int mChannelId = -1;
    QString mIp;
    QString mAgent;
    SocketReader* mSocketReader = nullptr;
    bool mIsDeleting = false;

    bool mIsData = false;

    bool mIsKick = false;

    bool mIsSocketDisconnected = false;

    QMutex mMutex;

    UpTime* mUpTime = nullptr;

    static qint64 mSocketBytesWait;


public:
    Client(int _channelId, const QString& _ip, const QString& _agent, SocketReader* _socketReader );
    ~Client();

    int id(){ return mId; }
    QString ip();
    int channelId(){ return mChannelId; }
    void sendStream(const QByteArray& data);
    void socketDisconnected();

    QJsonObject toJSon(bool isLoadPage = false, const QString& channelName = QString() );
    QString info();

    void kick(){ mIsKick = true; }
    bool isKick(){ return mIsKick; }

    static int globalId();

    static void setGlobalId(int globalId);

    void forceDisconnect();

    static void initStatic(qint64 waitBytes);
};



#endif // CLIENT_H
