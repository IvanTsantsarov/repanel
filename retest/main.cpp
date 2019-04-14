#include <QCoreApplication>
#include <QCommandLineParser>
#include <iostream>

#include "retest.h"
#include "../version.h"

static bool gIsTop = false;


void gQtMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    const char *file = context.file ? context.file : "";
    const char *function = context.function ? context.function : "";
    QString prefix;
    int line = 0;

    if( !msg.isEmpty() && '#' == msg[0] ) {
        QString lineStr = msg.mid(2, msg.indexOf(' ', 2) - 2);
        line = lineStr.toInt();
    }

    int col = 39;
    switch (type) {
    case QtDebugMsg:
        prefix ="D";
        col = 39;
        break;
    case QtWarningMsg:
        prefix = "W";
        col = 93;
        break;
    case QtCriticalMsg:
        prefix = "C";
        col = 91;
        break;
    case QtFatalMsg:
        prefix = "F";
        col = 95;
        break;

    default:
        prefix = "I";
        col = 99;
        break;
    }


    QString colStr = QString("\033[%1;49m").arg(col);
    prefix = QString("%1%2").arg(gIsTop ? QString("\033[%1;%2H").arg(line).arg(0) : "").arg(colStr);
/*
    QString outStr = QString("%1: %2 (%3:%4, %5) \n")
            .arg(prefix)
            .arg(localMsg.constData())
            .arg(file)
            .arg(context.line)
            .arg(function);
*/


        QString outStr = QString("%1%2\n")
                .arg(prefix)
                .arg(localMsg.constData());

    std::cout << outStr.toUtf8().data();
}


int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    app.setApplicationName("Retest");
    app.setApplicationVersion(VERSION);

    QCommandLineParser parser;

    QCommandLineOption setClientsOption("c", "clients", "Set number of clients (connections) per channel");
    parser.addOption(setClientsOption);

    parser.addPositionalArgument("r", "Reconnect if disconnected");
    parser.addPositionalArgument("t", "Show as top command");

    parser.addVersionOption();
    parser.addHelpOption();

    parser.process(app);
    QStringList posArgs = parser.positionalArguments();
    gIsTop = posArgs.contains("t");

    Retest tester;

    qInstallMessageHandler(gQtMessageOutput);

    if( !tester.startStreams( parser.value(setClientsOption).toInt(),
                              posArgs.contains("r")
                              )) {
        return -1;
    }

    return app.exec();
}
