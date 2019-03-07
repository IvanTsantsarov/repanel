#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include <QSettings>

#include "macros.h"
#include "os.h"
#include "compress.h"
#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

#include <iostream>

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

#include <QCommandLineParser>

int main(int argc, char *argv[])
{

    int exitCode = 0;

    try {
        do {
            qInstallMessageHandler(gQtMessageOutput);

            QCoreApplication app(argc, argv);

            QCommandLineParser parser;

            QCommandLineOption setDirOption("d", "Set working directory.");
            parser.addOption(setDirOption);

            QCommandLineOption runBackgroundOption("q", "Run quiet (on background).");
            parser.addOption(runBackgroundOption);
            parser.process(app);

            gLog.init();

            if( parser.isSet(setDirOption)) {

                QString dirName = parser.value(setDirOption);
                QDir::setCurrent(dirName);
            }
        #ifdef QT_NO_DEBUG
            else {
                QFile f(gPanelConfig.name());

                if( !f.exists() ) {
                    QDir::setCurrent("/repanel");
                    f.setFileName(gPanelConfig.name());

                    if( !f.exists() ) {
                        gLog.error(0, "Repanel missing config file!Aborting..");
                        gLog.flush();
                        exit(1);
                    }

                }
            }
        #endif

            if( parser.isSet(runBackgroundOption) ) {
                gLog.info(0, "Restarting on background...");
                gLog.flush();
                OS::startAppBackground();
            }


            gPanelConfig.init(PANEL_CONFIG_NAME, true);
            gChannelsConfig.init(CHANNELS_CONFIG_NAME, true);
            gGroupsConfig.init(GROUPS_CONFIG_NAME, true);
            gStreamConfig.init(STREAMS_CONFIG_NAME, true);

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
