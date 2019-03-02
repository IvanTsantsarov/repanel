#ifndef UNITTEST_H
#define UNITTEST_H

#include <QObject>

class UnitTest : public QObject
{
    Q_OBJECT
public:
    explicit UnitTest(QObject *parent = nullptr);

    static void httpConnectStreamServer(const QString& host, const QString &path, const QString &hostName);

signals:

public slots:
};

#endif // UNITTEST_H
