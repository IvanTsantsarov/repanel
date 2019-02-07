#include <QCoreApplication>

#include "logger.h"
#include "settings.h"
#include "version.h"

#include "manager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    gConf.init();

    Manager manager(&a);

/*
    // uncomment this to see 25% CPU usage :D :D :D
    while( !a.closingDown() )
    {
        a.processEvents();
    }

    return 0;
*/

    return a.exec();
}
