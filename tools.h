#ifndef TOOLS_H
#define TOOLS_H

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>

#include <QObject>

class QAbstractSocket;

class Tools : public QObject
{
    Q_OBJECT

    static QString filePathCorrect(const QString& path);
public:
    explicit Tools(QObject *parent = nullptr);

    static QString printSocketOptions(QAbstractSocket* s);
    static int str2int(const QString& str);
    static float str2float(const QString& str);
    static double str2double(const QString& str);
    static QString double2str(double value, int prec = 1);

    static QByteArray fileReadAll(const QString& filePath, bool* isOk = nullptr);
    static bool fileWrite(const QString &filePath, const QByteArray& data, bool isAppend = false);
    static bool fileAppend(const QString& filePath, const QByteArray &data);
    static bool fileExists(const QString& filePath);
    static QString fileReadAllUtf8(const QString& filePath, bool *isOk = nullptr);


    static QString json2str(const QJsonObject& json, bool isCompact = true);
    static QString json2str(const QJsonArray& jarr, bool isCompact = true);
    static QByteArray json2utf8(const QJsonObject& json, bool isCompact = true);
    static QByteArray json2utf8(const QJsonArray& jarr, bool isCompact = true);

    static float rnd(float min, float max);

    template< typename Map, typename List, typename Ptr>
    static List mapPtr2listPtr(const Map& map, bool checkNullPtr = false) {
        List list;
        list.reserve(map.size());
        foreach( Ptr* ptr, map ) {
            if( checkNullPtr && !ptr) continue;
            list.append(ptr);
        }

        return list;
    }

    template< typename T>
    static QList<T*> mapIntPtr2listPtr(const QMap<int, T*>& map, bool checkNullPtr = false)
    {
        return mapPtr2listPtr<QMap<int, T*>, QList<T*>, T>(map, checkNullPtr);
    }

    static QStringList grep(const QString& where, const QString &what);

    static QString ebibytesString(quint64 val);
    static QString ebibitsString(quint64 val);

    static QByteArray hash(const QByteArray& data);

    static void sleep(ulong msec);

signals:

public slots:
};

extern Tools gTools;

#endif // TOOLS_H
