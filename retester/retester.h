#ifndef TESTER_H
#define TESTER_H

#include <QElapsedTimer>
#include <QTcpSocket>
#include <QObject>
#include <QTimer>

class QTcpSocket;
class ChannelManager;

class RetesterStream : public QObject {
    Q_OBJECT

    QElapsedTimer* mTimer = nullptr;
    quint64 mBitrate = 0;

    QThread* mThread = nullptr;
    QTcpSocket* mSocket = nullptr;

    QString mHost, mPath;
    int mPort = 0;

    bool mIsConnected = false;
    bool mIsFinished = false;

public:
    RetesterStream(const QString& host, int port, const QString& path);
    ~RetesterStream();

    QString info();
    bool error(const QString& msg);
    QString bitrate();
    bool isConnected(){ return mIsConnected; }
    bool isFinished(){ return mIsFinished; }
    void exit();

private slots:
    void onStarted();
    void onFinished();
    void onData();
    void onConnected();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError);
};


class Retester : public QObject
{
    Q_OBJECT

    QList<RetesterStream*> mStreams;

    QTimer mTimer;

public:
    Retester();
    ~Retester();
    bool startStreams();
    void stopStreams();
private slots:
    void onUpdate();
};

#endif // TESTER_H
