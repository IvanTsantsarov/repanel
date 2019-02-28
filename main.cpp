#include <QCoreApplication>
#include <QDir>

#include "compress.h"
#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

void gQtMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    const char *file = context.file ? context.file : "";
    const char *function = context.function ? context.function : "";
    QString prefix;
    switch (type) {
    case QtDebugMsg:
        prefix = "Debug";
        break;
    case QtWarningMsg:
        prefix = "Warn";
        break;
    case QtCriticalMsg:
        prefix = "Crit";
        break;
    case QtFatalMsg:
        prefix = "Fatal";
        break;

    default:
        prefix = "Info";
        break;

    }


    gLog.debug( 4, QString("%1: %2 (%3:%4, %5)")
                .arg(prefix).arg(localMsg.constData())
                .arg(file)
                .arg(context.line)
                .arg(function) );

}


int main(int argc, char *argv[])
{
    qInstallMessageHandler(gQtMessageOutput);


#ifdef QT_DEBUG
    // make compression of the site
    gSite.inflateInFile("../repanel/res/site", "../repanel/res/site.comp", true);
    gSite.deflate("../repanel/res/site.comp");
#else
    // read compressed files from resources
    gSite.deflate(":/res/site.comp");
#endif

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
