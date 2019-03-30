#include <QCoreApplication>

#include "retest.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    Retest tester;

    if( !tester.startStreams()) {
        return -1;
    }

    return a.exec();
}
