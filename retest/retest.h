#ifndef RETEST_H
#define RETEST_H

#include <QElapsedTimer>
#include <QTcpSocket>
#include <QObject>
#include <QTimer>

class QTcpSocket;
class ChannelManager;

class RetestStream : public QObject {
    Q_OBJECT


    QElapsedTimer* mTimerData = nullptr;
    QElapsedTimer* mTimerBitrate = nullptr;

    quint64 mBitrate = 0;

    QThread* mThread = nullptr;
    QTcpSocket* mSocket = nullptr;

    int mInstance = 0;
    QString mHost, mPath;
    int mPort = 0;

    bool mIsConnected = false;
    bool mIsFinished = false;
    bool mIsReconnect = false;
    quint64 mDataSize = 0;

public:
    RetestStream(const QString& host, int port, const QString& path, int inst, bool isReconnect);
    ~RetestStream();

    QString info();
    bool error(const QString& msg);
    QString bitrate();
    bool isConnected(){ return mIsConnected; }
    bool isFinished(){ return mIsFinished; }
    void exit();
    void update();

private slots:
    void onStarted();
    void onFinished();
    void onData();
    void onConnected();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError);
};


class Retest : public QObject
{
    Q_OBJECT

    QList<RetestStream*> mStreams;

    QTimer mTimer;

public:
    Retest();
    ~Retest();
    bool startStreams(int instCount = 0, bool isReconnect = false);
    void stopStreams();
private slots:
    void onUpdate();
};

#endif // TESTER_H
