#include <QAbstractSocket>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>
#include <QThread>

#include "tools.h"
#include "logger.h"
#include "macros.h"



Tools gTools;

Tools::Tools(QObject *parent) : QObject(parent)
{
}



#define TOOLS_SOCKET_OPTION(__socket__, __opt__) << #__opt__ << "=" << __socket__->socketOption(QAbstractSocket::__opt__).toString() << "\n"
QString Tools::printSocketOptions(QAbstractSocket *s)
{
    QString result;
    QTextStream ts(&result);

    // QAbstractSocket::SendBufferSizeSocketOption;
    ts
    TOOLS_SOCKET_OPTION(s, LowDelayOption)
    TOOLS_SOCKET_OPTION(s, KeepAliveOption)
    TOOLS_SOCKET_OPTION(s, MulticastTtlOption)
    TOOLS_SOCKET_OPTION(s, MulticastLoopbackOption)
    TOOLS_SOCKET_OPTION(s, TypeOfServiceOption)
#if QT_LAST_VERSION
    TOOLS_SOCKET_OPTION(s, SendBufferSizeSocketOption)
    TOOLS_SOCKET_OPTION(s, ReceiveBufferSizeSocketOption)
    TOOLS_SOCKET_OPTION(s, PathMtuSocketOption)
#endif
;
    return result;
}

int Tools::str2int(const QString &str)
{
    return atoi(str.toUtf8().data());
}

float Tools::str2float(const QString &str)
{
    return static_cast<float>( atof(str.toUtf8().data()) );
}

double Tools::str2double(const QString &str)
{
    return atof(str.toUtf8().data());
}

QByteArray Tools::readAll(const QString &fileName, bool* isOk)
{
    QFile f(fileName);

    if( !f.exists() ) {
        if( isOk ) *isOk = false;
        gLog.error(2, QString("Tools::readAll(): File not exists %1").arg(fileName));
        return QByteArray();
    }

    if( !f.open(QIODevice::ReadOnly)) {
        if( isOk ) *isOk = false;
        gLog.error(2, QString("Tools::readAll(): Error opening %1").arg(fileName));
        return QByteArray();
    }

    if( isOk ) *isOk = true;
    return f.readAll();
}

QString Tools::readAllUtf8(const QString &fileName, bool* isOk )
{
    return QString::fromUtf8(readAll(fileName, isOk));
}

QString Tools::json2str(const QJsonObject &json, bool isCompact)
{
    return QString::fromUtf8(json2utf8(json, isCompact));
}

QString Tools::json2str(const QJsonArray &jarr, bool isCompact)
{   
    return QString::fromUtf8(json2utf8(jarr, isCompact));
}

QByteArray Tools::json2utf8(const QJsonObject &json, bool isCompact)
{
    QJsonDocument doc(json);

#if QT_LAST_VERSION
    return doc.toJson(isCompact ? QJsonDocument::Compact : QJsonDocument::Indented);
#else
    return doc.toJson();
#endif
}

QByteArray Tools::json2utf8(const QJsonArray &jarr, bool isCompact)
{
    QJsonDocument doc(jarr);

#if QT_LAST_VERSION
    return doc.toJson(isCompact ? QJsonDocument::Compact : QJsonDocument::Indented);
#else
    return doc.toJson();
#endif

}

float Tools::rnd(float min, float max)
{
    return min + (max - min) * (float)rand() / (float)RAND_MAX;
}

