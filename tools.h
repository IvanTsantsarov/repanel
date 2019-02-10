#ifndef TOOLS_H
#define TOOLS_H

#include <QObject>

class QAbstractSocket;

class Tools : public QObject
{
    Q_OBJECT
public:
    explicit Tools(QObject *parent = nullptr);

    static QString printSocketOptions(QAbstractSocket* s);

signals:

public slots:
};

extern Tools gTools;

#endif // TOOLS_H
