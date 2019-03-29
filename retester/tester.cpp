#include <QFile>
#include <QThread>
#include <QHostAddress>

#include "../macros.h"
#include "tester.h"

#define TESTER_CONNECTED_TIMEOUT 2000
#define TESTER_UPDATE_INTERVAL 1000
#define TESTER_STREAMS_FILE "streams"

#define KiB 1024ULL
#define MiB (KiB*KiB)
#define GiB (KiB*MiB)
#define TiB (KiB*GiB)


QString ebibitsString(quint64 val)
{
    qreal result;
    qreal div;
    QString suffix;

    if( val > TiB ) {
        suffix = "Tib";
        div = static_cast<qreal>(TiB);
    } else  if( val > GiB ) {
        suffix = "Gib";
        div = static_cast<qreal>(GiB);
    } else if( val > MiB ) {
        suffix = "Mib";
        div = static_cast<qreal>(MiB);
    } else if( val > KiB ) {
        suffix = "Kib";
        div = static_cast<qreal>(KiB);
    } else  {
        suffix = "b";
        div = 1;
    }

    result = 8.0 * static_cast<qreal>(val) / div;

    return QString("%1%2").arg(result, 0, 'f', 1).arg(suffix);
}


TesterStream::TesterStream(const QString &host, int port)
{
    mHost = host;
    mPort = port;

    mThread = new QThread;
    connect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
    connect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
    mThread->start();
}

QString TesterStream::info()
{
    return STR2("%1:%2", mHost, mPort);
}

bool TesterStream::error(const QString &msg)
{
    qCritical() << STR2("Stream:%1:%2", msg, info());
    return false;
}

QString TesterStream::bitrate()
{
    return ebibitsString(mBitrate);
}

void TesterStream::onStarted()
{
    mSocket = new QTcpSocket;
    connect(mSocket, SIGNAL(), this, SLOT() );
    mSocket->connectToHost(mHost, static_cast<quint16>(mPort));
    if( !mSocket->waitForConnected(TESTER_CONNECTED_TIMEOUT) ) {
        error("Stream connection timeout");
        return;
    }

    mTimer = new QElapsedTimer;
    mTimer->start();

    connect(mSocket, SIGNAL(readyRead()), this, SLOT(onData()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(mSocket, SLOT(error(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)) );
}

void TesterStream::onFinished()
{
    qDebug()<< "Thread finsihed:" << info();

    if( mTimer ) {
        delete mTimer;
        mTimer = nullptr;
    }

    if( mSocket ) {
        disconnect(mSocket, SIGNAL(readyRead()), this, SLOT(onData()) );
        disconnect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
        disconnect(mSocket, SLOT(error(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)) );
        mSocket->close();
        mSocket->deleteLater();
        mSocket = nullptr;
    }
}

TesterStream::~TesterStream()
{
    if( mThread ) {
        mThread->exit();
        disconnect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
        disconnect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
        delete mThread;
        mThread = nullptr;
    }
}


void TesterStream::onData()
{
    QByteArray data = mSocket->readAll();
    mBitrate = 8000LL * data.size() / mTimer->elapsed();
    mTimer->restart();
}

void TesterStream::onDisconnected()
{
    qInfo()<< "Stream disconnected:" << info();
}


Tester::Tester()
{
    connect(&mTimer, SIGNAL(timeout()), this, SLOT(onUpdate()));
    mTimer.start(TESTER_UPDATE_INTERVAL); // TODO: QObject::startTimer: Timers can only be used with threads started with QThread
}

Tester::~Tester()
{
    stopStreams();
}

bool Tester::startStreams()
{
    QFile f(TESTER_STREAMS_FILE);
    if(!f.exists()) {
        qCritical() << "Streams file not exists:" << TESTER_STREAMS_FILE;
        return false;
    }

    if( !f.open(QIODevice::ReadOnly)) {
        qCritical() << "Streams file error opening:" << TESTER_STREAMS_FILE;
        return false;
    }

    QStringList outputs;
    QString line = f.readLine();
    while( line.length()) {
        outputs.append(line);
        line = f.readLine();
    }

    qInfo() << "Read" << outputs.count() << "lines from " << TESTER_STREAMS_FILE;

    foreach( QString path, outputs) {
        QString host = path.left(path.indexOf(':'));
        int port = path.right(path.length() - host.length()).toInt();

        mStreams.append(new TesterStream(host, port));
    }

    return true;
}


void Tester::stopStreams()
{
    foreach( TesterStream* stream, mStreams ) {
        delete stream;
    }

    mStreams.clear();
}

void Tester::onUpdate()
{
    foreach( TesterStream* stream, mStreams ) {
        qInfo() << stream->info() << "=>" << stream->bitrate() << "\n";
    }
}


