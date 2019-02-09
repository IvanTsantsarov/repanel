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

    QByteArray mStreamData;
    bool mIsData = false;
    QTimer mTimerStream;
    void sendSocket(const QByteArray& data);
public:
    Client(const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    ~Client();
    void sendStream(const QByteArray& data);
    bool errorSending(){ return mErrorSending; }
    void kick();

private slots:
    void  onTimerStream();
};

#endif // CLIENT_H
