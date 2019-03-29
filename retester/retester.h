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
public:
    RetesterStream(const QString& host, int port, const QString& path);
    ~RetesterStream();

    QString info();
    bool error(const QString& msg);
    QString bitrate();

private slots:
    void onStarted();
    void onFinished();
    void onData();
    void onDisconnected();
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
