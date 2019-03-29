#ifndef TESTER_H
#define TESTER_H

#include <QElapsedTimer>
#include <QTcpSocket>
#include <QObject>
#include <QTimer>

class QTcpSocket;
class ChannelManager;

class TesterStream : public QObject {
    Q_OBJECT

    QElapsedTimer* mTimer = nullptr;
    quint64 mBitrate = 0;

    QThread* mThread = nullptr;
    QTcpSocket* mSocket = nullptr;

    QString mHost;
    int mPort = 0;
public:
    TesterStream(const QString& host, int port);
    ~TesterStream();

    QString info();
    bool error(const QString& msg);
    QString bitrate();

private slots:
    void onStarted();
    void onFinished();
    void onData();
    void onDisconnected();
};


class Tester : public QObject
{
    Q_OBJECT

    QList<TesterStream*> mStreams;

    QTimer mTimer;

public:
    Tester();
    ~Tester();
    bool startStreams();
    void stopStreams();
private slots:
    void onUpdate();
};

#endif // TESTER_H
