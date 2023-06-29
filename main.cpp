#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include <QSettings>
#include <iostream>
#include <QCommandLineParser>
#include <initializer_list>
#include <signal.h>
#include <unistd.h>

#include "macros.h"
#include "os.h"
#include "compress.h"
#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"
#include "exit_codes.h"

#ifdef CONSOLE_READER
#include "console_reader.h"
ConsoleReader gConsoleReader(false);
ConsoleReader* gConsoleReaderPtr = &gConsoleReader;
#endif



#define VERSION_FILE "version"

void gQtMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    if( gLog.verboseLevel() < 3 ) {
        return;
    }

    QByteArray localMsg = msg.toLocal8Bit();
    const char *file = context.file ? context.file : "";
    const char *function = context.function ? context.function : "";
    QString prefix;
    switch (type) {
    case QtDebugMsg:
        prefix = "D";
        break;
    case QtWarningMsg:
        prefix = "W";
        break;
    case QtCriticalMsg:
        prefix = "C";
        break;
    case QtFatalMsg:
        prefix = "F";
        break;

#if !QT_OLD_VERSION
    case QtInfoMsg:
        prefix = "Info";
        break;
#else
    default:
        prefix = "I";
        break;
#endif


    }

    QString outStr = QString("%1: %2 (%3:%4, %5) \n")
            .arg(prefix).arg(localMsg.constData())
            .arg(file)
            .arg(context.line)
            .arg(function);

    std::cout << outStr.toUtf8().data();
}


void ignoreUnixSignals(std::initializer_list<int> ignoreSignals) {
    // all these signals will be ignored.
    printf("Ignoring signals:");
    for (int sig : ignoreSignals) {
        signal(sig, SIG_IGN);
        printf("%d,", sig);
    }

    printf("\n");
}

void catchUnixSignals(std::initializer_list<int> quitSignals) {
    auto handler = [](int sig) -> void {
        // blocking and not aysnc-signal-safe func are valid
        printf("\nquit the application by signal(%d).\n", sig);
        QCoreApplication::quit();
    };

    sigset_t blocking_mask;
    sigemptyset(&blocking_mask);
    for (auto sig : quitSignals)
        sigaddset(&blocking_mask, sig);

    struct sigaction sa;
    sa.sa_handler = handler;
    sa.sa_mask    = blocking_mask;
    sa.sa_flags   = 0;

    for (auto sig : quitSignals) {
        if( sigaction(sig, &sa, nullptr) ) {
            printf("*** Cannot catch linux signal %d", sig);
        }
    }
}


int main(int argc, char *argv[])
{
    int exitCode = 0;

    try {
        do {
            // qInstallMessageHandler(gQtMessageOutput);

            QCoreApplication app(argc, argv);

#ifdef CONSOLE_READER
            gConsoleReader.start();
#endif

            catchUnixSignals({SIGQUIT, SIGINT, SIGTERM, SIGHUP, SIGPIPE});
            app.setApplicationName(NAME_LOW);
            app.setApplicationVersion(VERSION);

            QCommandLineParser parser;

            QCommandLineOption setDirOption("d", "dir", "Set working directory.");
            parser.addOption(setDirOption);

            QCommandLineOption runBackgroundOption("q", "quiet", "Run quiet (on background).");
            parser.addOption(runBackgroundOption);

            parser.addVersionOption();
            parser.addHelpOption();

            parser.process(app);

            gLog.init();

            if( parser.isSet(setDirOption)) {
                QString dirName = parser.value(setDirOption);
                if( !QDir::setCurrent(dirName) ) {
                    gLog.info(0, STR1("Cannot change dir to:%1", dirName));
                    gLog.flush();
                    dirName = "/repanel";
                    if( !QDir::setCurrent(dirName) ) {
                        gLog.error(0, STR1("Cannot change dir to:%1. Aborting...", QDir::current().path()));
                        gLog.flush();
                        exit(EXIT_CODE_CURENT_DIR);
                    }
                }
            }


            gPanelConfig.init(PANEL_CONFIG_NAME);
            gChannelsConfig.init(CHANNELS_CONFIG_NAME);
            gGroupsConfig.init(GROUPS_CONFIG_NAME);
            gStreamConfig.init(STREAMS_CONFIG_NAME);

            if( parser.isSet(runBackgroundOption) ) {
                gLog.info(0, "Restarting on background...");
                gLog.flush();
                OS::startAppBackground();
            }

            // overwrite version file
            QFile fileVersion(VERSION_FILE);
            if( !fileVersion.open(QIODevice::WriteOnly) ) {
                printf("*** Error! Cannot overwrite version file!");
            } else {
                fileVersion.write(VERSION);
                fileVersion.close();
            }

            gLog.setVerbose( gPanelConfig.Int("verbose") );

            Manager manager(&app);

            manager.init();

            exitCode = app.exec();
            }while( EXIT_CODE_RESTART == exitCode);
    } catch(...) {
        gLog.error(0, "##### !CRASHED! ######");
    }

    return exitCode;
}
