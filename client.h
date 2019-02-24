#ifndef CLIENT_H
#define CLIENT_H

#include <QTimer>
#include <QObject>
#include <QJsonObject>
#include <QString>
#include <QMutex>

class QTcpSocket;

class Client : public QObject
{
    Q_OBJECT

    static int mGlobalId;

    int mId = -1;
    int mChannelId = -1;
    QString mIp;
    QString mAgent;
    QTcpSocket* mSocket = nullptr;
    bool mIsDeleting = false;

    QByteArray mStreamData;
    bool mIsData = false;
    QTimer mTimerStream;
    void sendSocket(const QByteArray& data);

    bool mIsBuffered = false;

    bool mIsKick = false;

    QMutex mMutex;

public:
    Client(int _channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    ~Client();

    int id(){ return mId; }
    int channelId(){ return mChannelId; }
    void sendStream(const QByteArray& data);
    void setBuffered(bool is);

    QJsonObject toJSon(bool isRealtime = false);
    QString info();

    void kick(){ mIsKick = true; }
    bool isKick(){ return mIsKick; }

    static int globalId();

    static void setGlobalId(int globalId);

    void forceDisconnect();
private slots:
    void  onTimerStream();
};

#endif // CLIENT_H
