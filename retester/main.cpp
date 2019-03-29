#include <QCoreApplication>

#include "retester.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    Retester tester;

    if( !tester.startStreams()) {
        return -1;
    }

    return a.exec();
}
