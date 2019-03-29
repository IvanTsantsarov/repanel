#include <QFile>
#include <QThread>
#include <QHostAddress>
#include <QCoreApplication>

#include "../macros.h"
#include "retester.h"
#include "common_defs.h"

#define TESTER_CONNECTED_TIMEOUT 2000
#define TESTER_UPDATE_INTERVAL 1000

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


RetesterStream::RetesterStream(const QString &host, int port, const QString &path)
{
    mHost = host;
    mPort = port;
    mPath = path;

    mThread = new QThread;
    connect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
    connect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
    mThread->start();
}

QString RetesterStream::info()
{
    return STR3("%1:%2%3", mHost, mPort, mPath);
}

bool RetesterStream::error(const QString &msg)
{
    qCritical() << STR2("Stream:%1:%2", msg, info());
    return false;
}

QString RetesterStream::bitrate()
{
    return ebibitsString(mBitrate);
}

void RetesterStream::exit()
{
    mThread->exit(0);
}

void RetesterStream::onStarted()
{
    mSocket = new QTcpSocket;
    // connect(mSocket, SIGNAL(), this, SLOT() );
    mSocket->connectToHost(mHost, static_cast<quint16>(mPort));

    connect(mSocket, SIGNAL(connected()), this, SLOT(onConnected()));
    connect(mSocket, SIGNAL(readyRead()), this, SLOT(onData()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(mSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)) );
}

void RetesterStream::onError(QAbstractSocket::SocketError)
{
    qCritical() << "Error connecting " << info() << " " << mSocket->errorString();
}


void RetesterStream::onFinished()
{
    qDebug()<< "Thread finsihed:" << info();

    if( mTimer ) {
        delete mTimer;
        mTimer = nullptr;
    }

    if( mSocket ) {
        disconnect(mSocket, SIGNAL(readyRead()), this, SLOT(onData()) );
        disconnect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
        disconnect(mSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)) );
        mSocket->close();
        mSocket->deleteLater();
        mSocket = nullptr;
    }

    mIsFinished = true;
}

RetesterStream::~RetesterStream()
{
    if( mThread ) {
        mThread->exit();
        disconnect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
        disconnect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
        delete mThread;
        mThread = nullptr;
    }
}


void RetesterStream::onData()
{
    QByteArray data = mSocket->readAll();
    mBitrate = 8000ULL * static_cast<quint64>(data.size()) / static_cast<quint64>(mTimer->elapsed());
    mTimer->restart();
}

void RetesterStream::onConnected()
{
    mIsConnected = true;

    qInfo() << "Stream " << info() << " connected. Sending HTTP request...";

    // send request
    QString request = STR1("GET %1 HTTP/1.1\r\nUser-Agent:Retester\r\n\r\n", mPath);
    mSocket->write(request.toUtf8());

    mTimer = new QElapsedTimer;
    mTimer->start();
}

void RetesterStream::onDisconnected()
{
    qInfo()<< "Stream disconnected:" << info();
}


Retester::Retester()
{
    mTimer.moveToThread(qApp->instance()->thread());

    connect(&mTimer, SIGNAL(timeout()), this, SLOT(onUpdate()));
    mTimer.start(TESTER_UPDATE_INTERVAL); // TODO: QObject::startTimer: Timers can only be used with threads started with QThread
}

Retester::~Retester()
{
    stopStreams();
}

bool Retester::startStreams()
{
    QFile f(RETESTER_STREAMS_FILE);
    if(!f.exists()) {
        qCritical() << "Streams file not exists:" << RETESTER_STREAMS_FILE;
        return false;
    }

    if( !f.open(QIODevice::ReadOnly)) {
        qCritical() << "Streams file error opening:" << RETESTER_STREAMS_FILE;
        return false;
    }

    QStringList outputs;
    QString line = f.readLine();
    while( line.length()) {
        outputs.append(line);
        line = f.readLine();
    }

    qInfo() << "Read" << outputs.count() << "lines from " << RETESTER_STREAMS_FILE;

    int lineNum = 0;
    foreach( QString path, outputs) {
        lineNum ++;
        int index = path.indexOf(':');
        if( index < 0 ) {
            qCritical() << "Error parsing " << RETESTER_STREAMS_FILE <<" - symbol \":\" not found in line " << lineNum;
            continue;
        }

        index = path.indexOf(':', index + 1);
        if( index < 0 ) {
            qCritical() << "Error parsing " << RETESTER_STREAMS_FILE <<" - second symbol \":\" not found in line " << lineNum;
            continue;
        }

        QString host = path.left(index);
        index ++;
        int end = path.indexOf('/', index);
        if( index < 0 ) {
            qCritical() << "Error parsing " << RETESTER_STREAMS_FILE <<" - symbol \"/\" not found in line " << lineNum;
            continue;
        }

        QString portStr = path.mid(index, end - index);
        int port = portStr.toInt();

        QString subPath = path.mid(end).trimmed();
        mStreams.append(new RetesterStream(host, port, subPath));
    }

    qInfo() << " Started " << mStreams.count() << " streams";

    return true;
}


void Retester::stopStreams()
{
    foreach( RetesterStream* stream, mStreams ) {

        stream->exit();

        while(!stream->isFinished()) {
            qApp->instance()->thread()->wait(10);
        }

        delete stream;
    }

    mStreams.clear();
}

void Retester::onUpdate()
{
    foreach( RetesterStream* stream, mStreams ) {
        if( stream->isConnected()) {
            qInfo() << stream->info() << "=>" << stream->bitrate();
        }
    }
}


