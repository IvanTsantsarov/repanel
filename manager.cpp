#include <QDir>
#include <QCoreApplication>
#include <QNetworkInterface>

#include "manager.h"
#include "version.h"
#include "server_panel.h"
#include "server_stream.h"
#include "settings.h"
#include "tools.h"
#include "logger.h"
#include "system_info.h"
#include "process_stream.h"
#include "channel.h"
#include "channel_manager.h"
#include "client.h"
#include "macros.h"
#include "os.h"
#include "uptime.h"
#include "user_panel.h"
#include "exit_codes.h"
#include "games/game.h"


#define UPDATE_TIMEOUT 500
#define UPDATE_OUTPUT_TIMEOUT 500


Manager::Manager(QObject *parent) : QObject(parent)
{
    mUpTime = new UpTime;

    mChannelManager = new ChannelManager;

    mSystemInfo = new SystemInfo(mChannelManager, this);

    mServerPanel = new ServerPanel(this);
    mServerStream = new ServerStream(mChannelManager, this);

    mStdOut = new QFile;
    mStdOut->open(stdout, QIODevice::ReadOnly);

    connect( &mTimerUpdate, SIGNAL(timeout()), this, SLOT(onUpdate()) );
    mTimerUpdate.start(UPDATE_TIMEOUT);
}

Manager::~Manager()
{
    gLog.print("Deleting...");

    delete mServerStream;
    mServerStream = nullptr;

    delete mServerPanel;
    mServerPanel = nullptr;

    delete mSystemInfo;
    mSystemInfo = nullptr;

    delete mStdOut;
    mStdOut = nullptr;

    delete mChannelManager;
    mChannelManager = nullptr;

    delete mUpTime;
    mUpTime = nullptr;
}

void Manager::init()
{
    gOS.init();

    Process::setFastKill(gPanelConfig.Bool("fastKillProcess"));

    QString logo = QString::fromUtf8( Tools::fileReadAll(":/res/logo.txt") );
    logo = QString(logo).arg(VERSION).arg(
#ifdef QT_DEBUG
                "D"
#else
                "R"
#endif
                );
    gLog.print( logo, Logger::Color::FG_YELLOW );

    QString restreamerPath = gStreamConfig.String("restreamerPath");
    if( !gOS.runShellCmd(restreamerPath)) {
        gLog.error(0, STR2("*** Critical error! Restreamer tool \"%1\" specified in \"%2\" as \"restreamerPath\" value NOT EXISTS! Aborting...", restreamerPath, gStreamConfig.name()) );
        gLog.flush();
        exit(EXIT_CODE_RESTREAMER_TOOL);
    }

    gLog.answer(printNetworkInterfaces());

    int usersCount = UserPanel::userInit();
    gLog.answer( STR1("* Loaded %1 users", usersCount) );

    gLog.answer( "*************************************************");
    gLog.answer( STR1("Current directory is:\n%1", QDir::current().path()));
    gLog.answer( "*************************************************");

    QString out;
    gOS.runShellCmd("ps -A", false, &out);
    QStringList list = Tools::grep(out, "repanel");
    int newLinesCount = list.count();
    if( newLinesCount > 1) {
        gLog.warning(0, STR1("** Repanel started %1 times. ", newLinesCount) );
    }

    int refreshTimeout = gPanelConfig.Int("refreshTimeout");

    if( !mServerPanel->init() ) {
        gLog.error(0, "Initializing ServerPanel. Aborting...");
        gLog.flush();
        exit(EXIT_CODE_PANEL_INIT);
    }


    mSystemInfo->init( getNetworkInterface(), refreshTimeout);

    if( !gStreamConfig.Bool("disable") ) {
        mChannelManager->init();
        if( !mServerStream->listen() )
        {
            gLog.error(0, "Error listening for users and aboring. Is it port free?");
            gLog.flush();
            exit(EXIT_CODE_STREAMS_LISTENING);
        }


    } else {
        gLog.warning(0, QString("Channels disabled from %1").arg(STREAMS_CONFIG_NAME) );
    }


    if( !gPanelConfig.Bool("disabled") ) {
        if( !mServerPanel->listen(this) )
        {
            gLog.error(0, "Error listening for users and aboring. Is it port free?");
            gLog.flush();
            exit(EXIT_CODE_PANEL_LISTENING);
        }
    } else {
        gLog.warning(0, QString("Panel HTTP server disabled from %1").arg(PANEL_CONFIG_NAME) );
    }

    gLog.cleanLogs();

    Game::gamesInit();

    gLog.print("Loaded. Type \"help\" to see all commands...", Logger::Color::FG_CYAN);
}

QString Manager::getNetworkInterface()
{
    QString ifaceName = gPanelConfig.String("interface");;
    QString ifaceLocal, ip;

    if( ifaceName.isEmpty() ) {
        gLog.info(1, QString("Network interface missing in %1. Checking for available interfaces.").arg(gPanelConfig.name()) );

        QList<QNetworkInterface> ifList = QNetworkInterface::allInterfaces();
        foreach(QNetworkInterface iface, ifList)
        {
            QList<QNetworkAddressEntry> addrList = iface.addressEntries();
            foreach(QNetworkAddressEntry entry, addrList) {
                ip = QHostAddress( entry.ip().toIPv4Address()).toString();

                if( ip == "127.0.0.1") {
                    ifaceLocal = ifaceName;
                }

                if( ip != "0.0.0.0" && ip != "127.0.0.1") {
                    ifaceName = iface.humanReadableName();
                    gLog.info(0, STR2("Auto network i-face choosen: %1 (%2)", ifaceName, ip) );
                    break;
                }
            }

            if( !ifaceName.isEmpty() ) {
                break;
            }
        }
    }

    if( ifaceName.isEmpty() ) {
        gLog.info(0, STR2("No network i-face available: Using local host %1 (%2)...", ifaceName, ip) );
        ifaceName = ifaceLocal;
    }

    QNetworkInterface iface = QNetworkInterface::interfaceFromName(ifaceName);

    if( !iface.isValid() ) {
        gLog.error(0, QString("*** Critical! *** Network interface \"%1\" INVALID! Please specify it in %2! Aborting...")
                   .arg(ifaceName)
                   .arg(PANEL_CONFIG_NAME));
        gLog.flush();
        exit(EXIT_CODE_NETWORK_IFACE);
    };

    QNetworkInterface::InterfaceFlags flags = iface.flags();
    if( !flags.testFlag(QNetworkInterface::IsUp) ) {
        gLog.warning(0, QString("Network interface %1 from %2 IS DOWN!")
                     .arg(ifaceName)
                     .arg(PANEL_CONFIG_NAME));
    }

    if( !flags.testFlag(QNetworkInterface::IsRunning) ) {
        gLog.warning(0, QString("Network interface %1 from %2 is NOT RUNNING!")
                     .arg(ifaceName)
                     .arg(PANEL_CONFIG_NAME));
    }

    return ifaceName;
}

QString Manager::header(bool isName)
{
    return QString("%1%2 %3 %4")
            .arg(isName ? "Repanel " : "")
            .arg(mUpTime->string())
            .arg(mSystemInfo->stringNetwork())
            .arg(mSystemInfo->stringCpuMem());
}

QJsonObject Manager::headerJSon()
{
    QJsonObject json;
    json["tm"] = mUpTime->string();
    json["net"] = mSystemInfo->stringNetwork();
    json["cpu"] = mSystemInfo->stringCpu();
    json["mem"] = mSystemInfo->stringMem();
    return json;
}

void Manager::onUpdate()
{
    // this muset be replaces with ready read signal

    // check for command
    QByteArray ba = mStdOut->readAll();
    ba.replace('\n', '\0');
    onCommand( QString::fromUtf8( ba ) );

    mChannelManager->update();

    gLog.setHeader(header(true));
}



QString Manager::printNetworkInterfaces()
{
    QString str;
    QTextStream ts(&str);

    ts << "Network intefaces:\n";

    QList<QNetworkInterface> ifList = QNetworkInterface::allInterfaces();
    foreach(QNetworkInterface iface, ifList)
    {
        ts << "  Name: " << iface.humanReadableName() << " Addr: " << iface.hardwareAddress() << "\n";

        QList<QNetworkAddressEntry> addrList = iface.addressEntries();
        foreach(QNetworkAddressEntry entry, addrList)
            ts << "        IP: " << entry.ip().toString() << "\n";
    }

//    QNetworkAccessManager manager(this);
//    ts << "Current connection:" << manager.activeConfiguration().name() << "\n";

    return str;
}

