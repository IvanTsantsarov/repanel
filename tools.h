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
public:
    explicit Tools(QObject *parent = nullptr);

    static QString printSocketOptions(QAbstractSocket* s);
    static int str2int(const QString& str);
    static float str2float(const QString& str);
    static double str2double(const QString& str);
    static QByteArray readAll(const QString& fileName);
    static QString readAllUtf8(const QString& fileName);
    static QString json2str(const QJsonObject& json, bool isCompact = true);
    static QString json2str(const QJsonArray& jarr, bool isCompact = true);
    static float rnd(float min, float max);

signals:

public slots:
};

extern Tools gTools;

#endif // TOOLS_H
