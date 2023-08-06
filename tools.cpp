#include <QCryptographicHash>
#include <QAbstractSocket>
#include <QTextStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QThread>
#include <QDomDocument>

#include "tools.h"
#include "logger.h"
#include "macros.h"

#define KiB 1024ULL
#define MiB (KiB*KiB)
#define GiB (KiB*MiB)
#define TiB (KiB*GiB)


Tools gTools;

QString Tools::filePathCorrect(const QString &path)
{
    QString result = path;
    return result.replace("~", QDir::homePath());
}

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
#if !QT_4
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

QString Tools::double2str(double value, int prec)
{
    return QString::number(value, 'f', prec);
}

QByteArray Tools::fileReadAll(const QString &filePath, bool* isOk)
{
    QFile f(filePathCorrect(filePath));

    if( !f.exists() ) {
        if( isOk ) *isOk = false;
        gLog.error(1, QString("Tools::fileReadAll(): File not exists %1").arg(filePath));
        return QByteArray();
    }

    if( !f.open(QIODevice::ReadOnly)) {
        if( isOk ) *isOk = false;
        gLog.error(1, QString("Tools::fileReadAll(): Error opening %1").arg(filePath));
        return QByteArray();
    }

    if( isOk ) *isOk = true;
    return f.readAll();
}

bool Tools::fileWrite(const QString &filePath, const QByteArray &data, bool isAppend )
{
    QFile f(filePathCorrect(filePath));

    QIODevice::OpenMode mode = QIODevice::WriteOnly;
    if( f.exists() ) {
        if( isAppend ) {
            mode |= QIODevice::Append;
        } else {
            mode |= QIODevice::Truncate;
        }
    } else {
        mode = QIODevice::WriteOnly;
    }


    if( !f.open(mode) ) {
        gLog.error(1, QString("Tools::writeAll(): Error opening %1").arg(filePath));
        return false;
    }



    const qsizetype bytesWritten = f.write(data);
    if( bytesWritten != data.size()) {
        gLog.error(1, STR3("Tools::writeAll(): %1 bytes written from %2 for %3", bytesWritten, data.size(), filePath));
        return false;
    }

    return true;
}

QString Tools::fileReadAllUtf8(const QString &filePath, bool* isOk )
{
    return QString::fromUtf8(fileReadAll(filePath, isOk));
}

bool Tools::fileAppend(const QString &filePath, const QByteArray& data)
{
    return fileWrite(filePath, data, true);
}

bool Tools::fileExists(const QString &filePath)
{
    QFile file(filePathCorrect(filePath));
    return file.exists();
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
    return doc.toJson(isCompact ? QJsonDocument::Compact : QJsonDocument::Indented);
}

QByteArray Tools::json2utf8(const QJsonArray &jarr, bool isCompact)
{
    QJsonDocument doc(jarr);
    return doc.toJson(isCompact ? QJsonDocument::Compact : QJsonDocument::Indented);
}

QJsonDocument Tools::jsonFromString(const QString &str, bool isCompact)
{
    return QJsonDocument::fromJson(str.toUtf8());
}

float Tools::rnd(float min, float max)
{
    return min + (max - min) * static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

QStringList Tools::grep(const QString &where, const QString& what)
{
    QStringList list;
    int index = where.indexOf('\n');
    int start = 0;
    while( index >= 0) {
        QString line = where.mid(start, index-start);
        if( line.indexOf(what) >= 0) {
            list.append( line );
        }

        start = index + 1;
        index = where.indexOf('\n', start);
    }

    return list;
}

QStringList Tools::extractBetween(const QString &str, char left, char right)
{
    QStringList result;
    int start = str.indexOf(left);
    while(0 <= start) {
        start ++;
        int end = str.indexOf(right, start);
        if( 0 > end ) {
            return result;
        }

        result.append(str.mid(start, end - start));
        end ++;
        start = str.indexOf(left, end);
    }

    return result;
}

int Tools::similarity(const QString &str1, const QString &str2)
{
    int result = 0;

    int len1 = str1.length();
    int len2 = str2.length();

    if( len1 <= 0 || len2 <= 0) {
        return 0;
    }

    int bulls = 0;
    int cows = 0;

    int lenS, lenB;
    if( len1 < len2 ) {
        lenS = len1;
        lenB = len2;
    }else {
        lenS = len2;
        lenB = len1;
    }

    for( int i = 0; i < lenS; i++) {
        if( str1[i] == str2[i]) {
            bulls ++;
        }else
        if( str2.indexOf(str1[i]) >= 0 ) {
            cows ++;
        }
    }

    result = 100 * (bulls + cows/2) / lenB;
    return result;
}




QString Tools::ebibytesString(quint64 val)
{
    qreal result;
    qreal div;
    QString suffix;

    if( val > TiB ) {
        suffix = "TiB";
        div = static_cast<qreal>(TiB);
    } else  if( val > GiB ) {
        suffix = "GiB";
        div = static_cast<qreal>(GiB);
    } else if( val > MiB ) {
        suffix = "MiB";
        div = static_cast<qreal>(MiB);
    } else if( val > KiB ) {
        suffix = "KiB";
        div = static_cast<qreal>(KiB);
    } else  {
        suffix = "B";
        div = 1;
    }

    result = static_cast<qreal>(val) / div;

    return QString("%1 %2").arg(result, 0, 'f', 1).arg(suffix);
}

QString Tools::ebibitsString(quint64 val)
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

QByteArray Tools::hash(const QByteArray &data)
{
    QCryptographicHash cryptoHash(QCryptographicHash::Md5);
    cryptoHash.addData(data);
    return cryptoHash.result().toHex();
}

void Tools::sleep(ulong msec)
{
    QThread::currentThread()->msleep(msec);
}

bool Tools::saveBaMap(const QMap<QByteArray, QByteArray> &map, const QString &filePath)
{
    QFile f(filePath);
    if( !f.open(QIODevice::WriteOnly)) {
        return false;
    }

    QList<QByteArray> keys = map.keys();
    bool isFirstLine = true;
    foreach(QByteArray key, keys) {
        if( isFirstLine ) {
            isFirstLine = false;
        } else {
            f.write("\n");
        }

        f.write(key);
        f.write(",");
        f.write( map.value(key) );
    }

    return true;
}

bool Tools::loadBaMap(QMap<QByteArray, QByteArray> &map, const QString &filePath)
{
    bool isOk = false;
    QByteArray fileContent = Tools::fileReadAll(filePath, &isOk);
    if( !isOk) {
        return false;
    }

    QList<QByteArray> rows = fileContent.split('\n');
    foreach( QByteArray row, rows) {
        QList<QByteArray> couple = row.split(',');
        map.insert( couple[0], couple.count() > 1 ? couple[1] : QByteArray() );
    }

    return true;
}

QString Tools::multiply(const QString &str, int count)
{
    QString result;
    result.reserve(str.length() * count);
    for( int i = 0; i < count; i ++) {
        result.append(str);
    }

    return result;
}

QChar Tools::fromUtf8(const QString &str)
{
    return str[1];
}

bool Tools::xmlToJson(const QString &inPath, const QString &outPath)
{
    bool isOk = false;
    QString xml = Tools::fileReadAllUtf8(inPath, &isOk);
    if( !isOk) {
        gLog.answer( STR1("Error opening %1", inPath) );
        return false;
    }

    QString errStr;
    int errRow, errCol;
    QDomDocument doc("mydocument");
    if (!doc.setContent(xml, false, &errStr, &errCol, &errRow)) {
        return false;
    }

    // print out the element names of all elements that are direct children
    // of the outermost element.
    QDomElement docElem = doc.documentElement();

    QDomNode n = docElem.firstChild();
    while(!n.isNull()) {
        QDomElement e = n.toElement(); // try to convert the node to an element.
        if(!e.isNull()) {
            gLog.answer( e.tagName() + '|' + e.text() );
        }
        n = n.nextSibling();
    }

    return true;
}
