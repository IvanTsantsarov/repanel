#include "unittest.h"
#include "macros.h"

UnitTest::UnitTest(QObject *parent) : QObject(parent)
{

}

#include <QTcpSocket>

void UnitTest::httpConnectStreamServer(const QString &host, const QString& path, const QString &hostName)
{
    QTcpSocket socket;
    socket.connectToHost(host, 8080);
    if( !socket.waitForConnected(3000) ) {
        return;
    }


    QString str( STR1("GET %1 HTTP/1.1\r\n", path) );
    str.append("Accept:*/*\r\n");
    str.append("Accept-Language:en_US\r\n");
    str.append( STR1("Host:%1\r\n", hostName) );
    str.append("Range:bytes=0-\r\n");
    str.append("User-Agent:UnitTest\r\n\r\n");

    socket.write(str.toLatin1());
    socket.waitForBytesWritten();

    while( socket.waitForReadyRead(30000) ) {
        QByteArray ba = socket.readAll();
        QString respond = QString::fromUtf8(ba);
        qDebug() << respond;
    }
}


