#include <QCoreApplication>

#include "tester.h"

int main(int argc, char *argv[])
{
    Tester tester;

    QCoreApplication a(argc, argv);

    if( !tester.startStreams()) {
        return -1;
    }

    return a.exec();
}
