#ifndef PUSSY_H
#define PUSSY_H

#include <QList>
#include <QString>

class Pussy
{
    QByteArray mLast;
public:
    Pussy();
    const char* get();
};

extern Pussy gPussy;

#endif // PUSSY_H
