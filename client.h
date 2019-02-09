#ifndef CLIENT_H
#define CLIENT_H

#include <QString>

class QTcpSocket;

class Client
{
    QString mIp;
    QString mAgent;
    QTcpSocket* mSocket = nullptr;
    bool mErrorSending = false;
    bool mIsDeleting = false;
public:
    Client(const QString& _ip, const QString& _agent, QTcpSocket* _socket);
    ~Client();
    bool sendStream(const QByteArray& data);
    bool errorSending(){ return mErrorSending; }
    void kick();
};

#endif // CLIENT_H
