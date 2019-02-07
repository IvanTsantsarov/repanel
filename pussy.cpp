#include <QFile>
#include <QTime>

#include "pussy.h"
#include "macros.h"

#define PUSSY_COUNT 10UL

Pussy gPussy;

Pussy::Pussy()
{

}

const char *Pussy::get()
{
    srand( UINT(QTime::currentTime().msec()) );

    unsigned long long rnd = PUSSY_COUNT * static_cast<unsigned long long>(rand());
    unsigned long long index = rnd / RAND_MAX;

    if( index < 1 ) {
        index = 1;
    } else
    if( index > PUSSY_COUNT ) {
        index = PUSSY_COUNT;
    }

    QFile file(QString(":/res/pussy/%1").arg(index));
    file.open(QIODevice::ReadOnly);
    mLast = file.readAll();
    mLast.append('\0');

    return mLast.data();
}
