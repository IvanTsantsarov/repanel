#include <QCoreApplication>

#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    gPanelConfig.init(PANEL_CONFIG_NAME, true);
    gChannelsConfig.init(CHANNELS_CONFIG_NAME, true);
    gGroupsConfig.init(GROUPS_CONFIG_NAME, true);
    gStreamsConfig.init(STREAMS_CONFIG_NAME, true);

    gLog.setVerbose( gPanelConfig.Int("verbose") );

    Manager manager(&a);

    manager.init();

    return a.exec();
}
