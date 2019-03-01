#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include <QSettings>

#include "macros.h"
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


int main(int argc, char *argv[])
{

#ifdef QT_DEBUG
    // make compression of the site
    qDebug() << "Infalting \"../repanel/res/site\"";
    if( gSite.inflateInFile("../repanel/res/site", "../repanel/res/site.comp", true) ){
        qDebug() << "Inflated in \"../repanel/res/site.comp\"";
        qDebug() << "Now you must build again to include compressed site into the resources";
    } else {
        qDebug() << "Error inflating - maybe directory is missing. Will use site from the resources...";
        // read compressed files from resources
        if( !gSite.deflate(":/res/site.comp") ) {
            qDebug() << "*** Error deflating \":/res/site.comp\"!";
        }
    }
#else
    // read compressed files from resources
    if( !gSite.deflate(":/res/site.comp") ) {
        qDebug() << "*** Error deflating \":/res/site.comp\"!";
    }
#endif


    qInstallMessageHandler(gQtMessageOutput);

    QString dirName;
    if( argc > 1 ) {
        dirName = QString::fromUtf8(argv[1]);
        QDir::setCurrent(dirName);
    }

    QCoreApplication a(argc, argv);

    gLog.init();

    gPanelConfig.init(PANEL_CONFIG_NAME, true);
    gChannelsConfig.init(CHANNELS_CONFIG_NAME, true);
    gGroupsConfig.init(GROUPS_CONFIG_NAME, true);
    gStreamConfig.init(STREAMS_CONFIG_NAME, true);

    gLog.setVerbose( gPanelConfig.Int("verbose") );

    Manager manager(&a);

    manager.init();

    return a.exec();
}
