#include <QCoreApplication>

#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    gPanelConfig.init(SETTINGS_NAME, true);
    gChannelsConfig.init(CHANNELS_NAME, true);
    gGroupsConfig.init(GROUPS_NAME, true);
    gStreamsConfig.init(STREAMS_NAME, true);

    Manager manager(&a);

    manager.init();

    return a.exec();
}
