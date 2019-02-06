#include <QCoreApplication>

#include "server.h"
#include "logger.h"
#include "settings.h"
#include "version.h"
#include "pussy.h"



void doCommand(const QString& cmd)
{
    if( cmd.isEmpty() ) {
        return;
    }

    if( cmd == "pussy" ) {
        printf("%s", gPussy.get());
    } else
    if( cmd == "exit" || cmd == "quit" ) {
        exit(0);
    }
}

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

    gConf.init();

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

    Server server(&a);

    server.listen();

    while( !a.closingDown() )
    {
        a.processEvents();
        doCommand(gLog.updateCommands());
    }


    return 0;
}
