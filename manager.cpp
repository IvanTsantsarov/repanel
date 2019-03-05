#include <QNetworkInterface>

#include <QDir>
#include <QCoreApplication>

#include "manager.h"
#include "version.h"
#include "pussy.h"
#include "server_panel.h"
#include "server_stream.h"
#include "settings.h"
#include "tools.h"
#include "logger.h"
#include "process_top.h"
#include "process_stream.h"
#include "process_network.h"
#include "channel.h"
#include "group.h"
#include "channel_manager.h"
#include "client.h"
#include "macros.h"
#include "os.h"
#include "uptime.h"


#define UPDATE_TIMEOUT 500
#define UPDATE_OUTPUT_TIMEOUT 500


Manager::Manager(QObject *parent) : QObject(parent)
{
    mUpTime = new UpTime;

    mChannelManager = new ChannelManager;

    mProcessTop = new ProcessTop(mChannelManager, this);
    mProcessNetwork = new ProcessNetwork(this);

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

    delete mProcessTop;
    mProcessTop = nullptr;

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

    QString logo = QString::fromUtf8( Tools::readAll(":/res/logo.txt") );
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
        exit(-1);
    }

    gLog.answer(printNetworkInterfaces());

    gLog.answer( "*************************************************");
    gLog.answer( STR1("Current directory is:\n%1", QDir::current().path()));
    gLog.answer( "*************************************************");

    QString out;
    gOS.runShellCmd("ps -A", false, &out);
    QStringList list = Tools::grep(out, "repanel");
    int newLinesCount = list.count();
    if( newLinesCount > 1) {
        gLog.warning(0, "*** Repanel started more then one time! ");
    }

    int refreshTimeout = gPanelConfig.Int("refreshTimeout");

    if( !mServerPanel->init() ) {
        gLog.error(0, "Initializing ServerPanel. Aborting...");
        exit(-2);
    }


    mProcessTop->init();

    mProcessNetwork->init( getNetworkInterface(), refreshTimeout);

    if( gStreamConfig.Bool("enabled") ) {
        mChannelManager->init();
        mServerStream->listen();

    } else {
        gLog.warning(0, QString("Channels disabled from %1").arg(STREAMS_CONFIG_NAME) );
    }


    if( gPanelConfig.Bool("enabled") ) {
        mServerPanel->listen(this);
    } else {
        gLog.warning(0, QString("Panel HTTP server disabled from %1").arg(PANEL_CONFIG_NAME) );
    }

    gLog.cleanLogs();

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
        exit(2);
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



void Manager::printHelp()
{
    gLog.answer( "Usage:repanel [command]\n"
                 "Commands:\n"
                 "~~~~~~~~~\n"
                 "   groups: Print all groups\n"
                 "   channel [id] [on/off/del]: Prints channel info with specified id.\n"
                 "                              if switch it ON or OFF or DELETES it and\n"
                 "                              save the channels config file\n"
                 "   channels [groupId]/[save]: Prints channels from specified group id or\n"
                 "                              saves all channels\n"
                 "   client [id]: Prints client info for specified id\n"
                 "   clients [channelId]: Prints all clients from specified channel with an id\n"
                 "   cls: Clear screen\n"
                 "   conf [1..4]: Prints config: 1-channels, 2-groups, 3-panel, 4-streams\n"
                 "   exit: Quits programs\n"
                 "   import [ovr] [path to m3u]: Import m3u input channels list. if \"ovr\" is the\n"
                 "                               first argument - current channels list will be overwritten"
                 "   head: Show/hide header\n"
                 "   help: Print this help\n"
                 "   kick [clientId]: Disconnect client with specified id \n"
                 "   r: Repeat last command\n"
                 "   pussy: Yet another sweety\n"
                 "   restart: Restart Repanel. You can use also command \"brexit\"\n"
                 "   stream [id]: Print stream info\n"
                 "   verb [0..3]: Set verbose level\n"
                 "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
                 " * - To be announced" );
}


void Manager::onCommand(QString str)
{
    if( str.isEmpty() ) {
        return;
    }

    str = str.toLower();

    if( str == "r" ) {
        str = mLastCommand;
    } else {
        mLastCommand = str;
    }

    QStringList ls = str.split(" ");
    QString cmd = ls.first();
    gLog.cmd( str );

    int argCount = ls.count() - 1;
    QString str1, str2;
    int int1 = 0;

    if( argCount ) {
        str1 = ls.at(1);
        QTextStream(&str1) >> int1;

        if( argCount > 1)
            str2 = ls.at(2);
    }

    if( cmd == "groups" ) {
        ChannelManager::GroupList list = mChannelManager->groups();

        if( list.count() ) {
            gLog.answer( QString("% froups found:").arg(list.count()) );
            foreach( Group* g, list) {
                gLog.answer( g->info() );
            }
        } else {
            gLog.answer( "No groups found!" );
        }
    } else if( cmd == "channel" ) {
        if( argCount ) {
            Channel* ch = mChannelManager->channel(int1);
            if( !ch ) {
                gLog.answer( QString("Error: Channel with id=%1 not found!").arg(int1) );
                return;
            }

            if( argCount == 1) {
                gLog.print(ch->info());
            } else {
                if( str2 == "on" ) {
                    if( ch->isEnabled() ) gLog.answer( QString("Channel %1 is already ON").arg(int1) );
                    else mChannelManager->enableChannel(ch->id(), true);
                } else if( str2 == "off" ) {
                    if( !ch->isEnabled() ) gLog.answer( QString("Channel %1 is already OFF").arg(int1) );
                    else mChannelManager->enableChannel(ch->id(), false);
                } else if( str2 == "del" ) {
                    if( channelDelete(int1)) {
                        gLog.answer( QString("Channel %1 deleted").arg(int1) );
                    } else {
                        gLog.answer( QString("Error: Channel not deleted").arg(int1) );
                    }
                } else {
                    gLog.answer( "Error: channel second argument can be ON or OFF.");
                }
            }

            return;
        }
    } else if( cmd == "channels" ) {

        int groupId = -1;

        if( argCount ) {

            if( str1 == "save") {
                mChannelManager->save();
                gLog.info( 0, QString("%1 shannels saved.").arg(mChannelManager->channelsCount()) );
                return;
            }
            groupId = int1;
        }

        ChannelManager::ChannelList list = mChannelManager->channelsFromGroup(groupId);
        gLog.answer( groupId < 0 ? STR1("All channels (%1):", list.count() ) : STR2("Found %2 hhannels from group %1:", groupId, list.count()) );

        foreach(Channel* ch, list) {
            gLog.answer( STR2("== Channel %1 (%2) ==", ch->name(), ch->id()) );
            gLog.answer( ch->info() );
        }

    } else if( cmd == "client" ) {
        if( argCount ) {
            Client* cl = mChannelManager->client(int1);
            if( !cl ) {
                gLog.answer( QString("Error: Client with id=%1 not found!").arg(int1) );
                return;
            }
            gLog.print(cl->info());
        }
    } else if( cmd == "clients" ) {
        int channelId = -1;

        if( argCount ) {
            channelId = argCount;
        }


        ChannelManager::ClientList list = mChannelManager->clients(channelId);

        gLog.answer( channelId < 0 ?
                         QString( "All clients are %1:").arg(list.count())
                       : QString("Found %1 clients for channel %1:").arg(list.count()).arg(int1) );

        foreach(Client* cl, list) {
            gLog.answer( cl->info() );
        }

    } else if( cmd == "cls" ) {
        gLog.cuClear();
    } else if( cmd == "conf" ) {
        switch(int1) {
        case 1: gLog.answer( gChannelsConfig.toString() ); break;
        case 2: gLog.answer( gGroupsConfig.toString() ); break;
        case 3: gLog.answer( gPanelConfig.toString() ); break;
        case 4: gLog.answer( gStreamConfig.toString() ); break;
        }

    } else if( cmd == "exit" ||  cmd == "quit") {
        qApp->quit();
    } else if( cmd == "import" ) {
        if( str1.isEmpty() ) {
            gLog.answer("Error: path is empty");
            return;
        }

        QString path;

        bool isOverwrite;
        if( argCount > 1 ) {
            if( str1 != "ovr") {
                gLog.answer("First argument can be only \"ovr\"! ");
                return;
            }

            isOverwrite = true;
            path = str2;
        }else {
            isOverwrite = false;
            path = str1;
        }

        if( !mChannelManager->importM3u(path, isOverwrite) ) {
            gLog.error( 0, STR1("Error importing %1", path) );
        }

    } else if( cmd == "head" ) {
        gLog.showHeader(!gLog.isHeader());
    } else if( cmd == "help" ) {
        printHelp();
    } else if( cmd == "kick" ) {
        if( argCount < 1 ) {
            gLog.answer("Error:Kick is missing client ID.");
        }else if( !mChannelManager->kickClient(int1) ) {
            gLog.answer( QString("Error:Kick client with ID=%1 not found.").arg(int1) );
        }
    } else if( cmd == "net" ) {
        gLog.answer( mProcessNetwork->string() );
    } else if( cmd == "pussy" ) {
        gLog.answer(gPussy.get() );
    } else if( cmd == "restart" || cmd == "brexit" ) {
        gOS.restartApp();
    } else if( cmd == "verb" ) {
        if( !argCount ) {
            gLog.answer( QString("Verbose level=%1").arg(gLog.verboseLevel()) );
        } else {
            gLog.setVerbose(int1);
        }
    } else {
        gLog.answer( QString("Unknown command: %1").arg(cmd) );
    }
}


QString Manager::header(bool isName)
{
    return QString("%1%2 %3 %4")
            .arg(isName ? "Repanel " : "")
            .arg(mUpTime->string())
            .arg(mProcessNetwork->string())
            .arg(mProcessTop->string());
}

QJsonObject Manager::headerJSon()
{
    QJsonObject json;
    json["tm"] = mUpTime->string();
    json["net"] = mProcessNetwork->string();
    json["cpu"] = mProcessTop->stringCpu();
    json["mem"] = mProcessTop->stringMem();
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

bool Manager::channelEnable(int id, bool is)
{
    Channel* ch = mChannelManager->channel(id);
    if( !ch) {
        return false;
    }

    mChannelManager->enableChannel(ch->id(), is );
    return true;
}

bool Manager::channelDelete(int id)
{
    return mChannelManager->channelDelete(id);
}

bool Manager::channelsEnable(int groupId, bool is)
{
    return true;
}


