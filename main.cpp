#include <QCoreApplication>

#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    gConf.init(SETTINGS_NAME, true);
    gChannels.init(CHANNELS_NAME, true);
    gGroups.init(GROUPS_NAME, true);

    Manager manager(&a);

    manager.init();

    return a.exec();
}
