#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QTimer>

class QTcpSocket;

class Client : public QObject
{
    Q_OBJECT

    QString mIp;
    QString mAgent;
    QTcpSocket* mSocket = nullptr;
    bool mErrorSending = false;
    bool mIsDeleting = false;
    int mChannelId = -1;

    QByteArray mStreamData;
    bool mIsData = false;
    QTimer mTimerStream;
    void sendSocket(const QByteArray& data);
public:
    Client(int _channelId, const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    ~Client();

    int channelId(){ return mChannelId; }
    void sendStream(const QByteArray& data);
    bool errorSending(){ return mErrorSending; }
    void kick();

private slots:
    void  onTimerStream();
};

#endif // CLIENT_H
