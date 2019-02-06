#include <QCoreApplication>

#include "logger.h"
#include "version.h"
#include "pussy.h"


void printHelp()
{
    printf("Usage:repanel [command]\n");

    printf("Commands:\n");
    printf("~~~~~~~~~\n");
    printf("  help: No help at all for you\n");
    printf("  pussy: Yet another pussy\n");
}

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    gPussy.get();

    if( argc > 1) {

        if( !strcmp( argv[1], "help") ) {
            printHelp();
        }else
        if( !strcmp( argv[1], "pussy") ) {
            printf("%s", gPussy.get());
        }else {
            printHelp();
        };

        return 1;
    }

    printf("===============\n");
    printf("Repanel v.%d\n", VERSION);
    printf("===============\n");

    return a.exec();
}
