#include <QCoreApplication>
#include <QCommandLineParser>

#include "retest.h"
#include "../version.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("Retest");
    app.setApplicationVersion(VERSION);

    QCommandLineParser parser;

    QCommandLineOption setClientsOption("c", "clients", "Set number of clients (connections) per channel");
    parser.addOption(setClientsOption);

    parser.addVersionOption();
    parser.addHelpOption();

    parser.process(app);

    Retest tester;

    if( !tester.startStreams(parser.value(setClientsOption).toInt())) {
        return -1;
    }

    return app.exec();
}
