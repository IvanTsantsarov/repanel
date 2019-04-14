#include <QFile>
#include <QThread>
#include <QHostAddress>
#include <QUrl>
#include <QCoreApplication>

#include "../macros.h"
#include "retest.h"
#include "common_defs.h"

#define TESTER_NOSTREAM_TIMEOUT 3000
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


RetestStream::RetestStream(const QString &host, int port, const QString &path, int inst, bool isReconnect)
{
    mIsReconnect = isReconnect;
    mInstance = inst;
    mHost = host;
    mPort = port;
    mPath = path;

    mTimerBitrate = new QElapsedTimer;
    mTimerBitrate->start();

    mThread = new QThread;
    connect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
    connect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
    mThread->start();
}

QString RetestStream::info()
{
    return QString("%1%2:%3%4")
            .arg(mInstance ? STR1("[%1]", mInstance) : "")
            .arg(mHost)
            .arg(mPort)
            .arg(mPath);
}

bool RetestStream::error(const QString &msg)
{
    qCritical() << STR2("Stream:%1:%2", msg, info());
    return false;
}

QString RetestStream::bitrate()
{
    return ebibitsString(mBitrate);
}

void RetestStream::exit()
{
    mThread->exit(0);
}

void RetestStream::update()
{
    quint64 elapsed = static_cast<quint64>(mTimerBitrate->elapsed());
    if( !elapsed ) {
        elapsed = 1;
    }
    mBitrate = 8000ULL * static_cast<quint64>(mDataSize) / elapsed;
    mDataSize = 0;
    mTimerBitrate->restart();
}

void RetestStream::onStarted()
{
    mSocket = new QTcpSocket;
    // connect(mSocket, SIGNAL(), this, SLOT() );
    mSocket->connectToHost(mHost, static_cast<quint16>(mPort));

    connect(mSocket, SIGNAL(connected()), this, SLOT(onConnected()));
    connect(mSocket, SIGNAL(readyRead()), this, SLOT(onData()) );
    connect(mSocket, SIGNAL(disconnected()), this, SLOT(onDisconnected()));
    connect(mSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(onError(QAbstractSocket::SocketError)) );
}

void RetestStream::onError(QAbstractSocket::SocketError)
{
    qCritical() << "Error connecting " << info() << " " << mSocket->errorString();
}


void RetestStream::onFinished()
{
    qDebug()<< "Thread finsihed:" << info();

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

RetestStream::~RetestStream()
{
    if( mThread ) {
        mThread->exit();
        disconnect(mThread, SIGNAL(started()), this, SLOT(onStarted()));
        disconnect(mThread, SIGNAL(finished()), this, SLOT(onFinished()));
        delete mThread;
        mThread = nullptr;
    }

    if( mTimerBitrate ) {
        delete mTimerBitrate;
        mTimerBitrate = nullptr;
    }

    if( mTimerData ) {
        delete mTimerData;
        mTimerData = nullptr;
    }
}


void RetestStream::onData()
{
    QByteArray data = mSocket->readAll();
    int dataSize = data.size();
    mDataSize += static_cast<quint64>(data.size());

    const char* ptr = data.data();
    bool isPrintable = true;
    for( int i = 0; i < dataSize; i ++) {
        const char ch = ptr[i];
        if( !isprint(ch) && ch != '\r' && ch != '\n' ) {
            isPrintable = false;
            break;
        }
    }

    if( isPrintable ) {
        qDebug() << info() << ">>" << QString::fromUtf8(data);
    }
}

void RetestStream::onConnected()
{
    mIsConnected = true;

    qDebug() << "Stream " << info() << " connected. Sending HTTP request...";

    // send request
    QString request = STR1("GET %1 HTTP/1.1\r\nUser-Agent:Retest\r\n\r\n", mPath);
    mSocket->write(request.toUtf8());

    mTimerData = new QElapsedTimer;
    mTimerData->start();
}

void RetestStream::onDisconnected()
{
    mIsConnected = false;

    if( mIsReconnect ) {
        mSocket->connectToHost(mHost, static_cast<quint16>(mPort));
        qDebug()<< "Stream reconnecting:" << info();
        return;
    }

    qDebug()<< "Stream disconnected:" << info();

    if( mTimerData ) {
        delete mTimerData;
        mTimerData = nullptr;
    }

    mThread->exit(1);
}


Retest::Retest()
{
    mTimer.moveToThread(qApp->instance()->thread());

    connect(&mTimer, SIGNAL(timeout()), this, SLOT(onUpdate()));
    mTimer.start(TESTER_UPDATE_INTERVAL); // TODO: QObject::startTimer: Timers can only be used with threads started with QThread
}

Retest::~Retest()
{
    stopStreams();
}

bool Retest::startStreams(int instCount, bool isReconnect)
{
    if( instCount < 1 ) {
        instCount = 1;
    }

    QFile f(RETEST_STREAMS_FILE);
    if(!f.exists()) {
        qCritical() << "Streams file not exists:" << RETEST_STREAMS_FILE;
        return false;
    }

    if( !f.open(QIODevice::ReadOnly)) {
        qCritical() << "Streams file error opening:" << RETEST_STREAMS_FILE;
        return false;
    }

    QStringList outputs;
    QString line = f.readLine();
    while( line.length()) {
        outputs.append(line.trimmed());
        line = f.readLine();
    }

    qDebug() << "Read" << outputs.count() << "lines from " << RETEST_STREAMS_FILE;


    int lineNum = 0;
    foreach( QString line, outputs) {
        lineNum ++;

        QUrl url(line);
        if( url.host().isEmpty() ) {
            qCritical() << "Missing host at line " << lineNum;
            continue;
        }

        if( !url.port() ) {
            qCritical() << "Missing port at line " << lineNum;
            continue;
        }

        for( int i = 0; i < instCount; i ++ ) {
            mStreams.append(new RetestStream(url.host(), url.port(), url.path(), i, isReconnect));
        }
    }

    qDebug() << "* Started " << mStreams.count() << " streams";

    return true;
}


void Retest::stopStreams()
{
    foreach( RetestStream* stream, mStreams ) {

        stream->exit();
        delete stream;
    }

    mStreams.clear();
}

void Retest::onUpdate()
{
    bool isFinished = true;
    int index = 1;
    foreach( RetestStream* stream, mStreams ) {
        if( stream->isConnected()) {
            stream->update();
            index ++;
            qDebug() << "#" << index << stream->info() << "=>" << stream->bitrate();
        }

        if( !stream->isFinished() ) {
            isFinished = false;
        }
    }

    if( isFinished ) {
        qDebug() << "All threads finished! Bye!";
        qApp->quit();
    }
}


