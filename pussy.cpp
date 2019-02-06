#include <QFile>
#include "pussy.h"

#define PUSSY_COUNT 10

Pussy gPussy;

Pussy::Pussy()
{

}

const char *Pussy::get()
{
    int index = PUSSY_COUNT * rand() / RAND_MAX;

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
