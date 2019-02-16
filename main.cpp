#include <QCoreApplication>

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
    case QtInfoMsg:
        prefix = "Info";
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
    }


    gLog.debug( 2, QString("%1: %2 (%3:%4, %5)")
                .arg(prefix).arg(localMsg.constData())
                .arg(file)
                .arg(context.line)
                .arg(function) );

}


int main(int argc, char *argv[])
{
    qInstallMessageHandler(gQtMessageOutput);

    QCoreApplication a(argc, argv);

    gLog.init();

    QString ifaceName;
    if( argc > 1 ) {
        ifaceName = QString::fromUtf8(argv[1]);
    }

    gPanelConfig.init(PANEL_CONFIG_NAME, true);
    gChannelsConfig.init(CHANNELS_CONFIG_NAME, true);
    gGroupsConfig.init(GROUPS_CONFIG_NAME, true);
    gStreamsConfig.init(STREAMS_CONFIG_NAME, true);

    gLog.setVerbose( gPanelConfig.Int("verbose") );

    Manager manager(&a);

    manager.init(ifaceName);

    return a.exec();
}
