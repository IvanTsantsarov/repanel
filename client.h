#ifndef CLIENT_H
#define CLIENT_H

#include <QTimer>
#include <QObject>
#include <QJsonObject>
#include <QString>
#include <QMutex>

class QTcpSocket;
class UpTime;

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

    bool mIsKick = false;

    QMutex mMutex;

    UpTime* mUpTime = nullptr;

public:
    Client(int _channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket );
    ~Client();

    int id(){ return mId; }
    QString ip();
    int channelId(){ return mChannelId; }
    void sendStream(const QByteArray *data = nullptr);
    void clearStream();

    QJsonObject toJSon(bool isLoadPage = false, const QString& channelName = QString() );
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
