#include <QCoreApplication>

#include "manager.h"
#include "pussy.h"
#include "server_panel.h"
#include "server_stream.h"
#include "settings.h"
#include "logger.h"
#include "process_top.h"
#include "process_stream.h"
#include "process_network.h"
#include "channel.h"
#include "macros.h"
#include "os.h"

#define UPDATE_TIMEOUT 500

Manager::Manager(QObject *parent) : QObject(parent)
{
    mStart = QDateTime::currentDateTime();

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
}

void Manager::init()
{
    gOS.init();

    QFile f(":/res/logo.txt");
    f.open(QIODevice::ReadOnly);
    gLog.print( QString::fromUtf8(f.readAll()), Logger::Color::FG_YELLOW );
    gLog.print("Type \"help\" to see all commands...", Logger::Color::FG_CYAN);
    f.close();

    QString interface = gPanelConfig.String("interface");
    int refreshTimeout = gPanelConfig.Int("refreshTimeout");

    if( interface.isEmpty() ) {
        gLog.error(0, QString("*** Critical! *** Network interface name missing in %1. Add \"interface\" field in config file! Aborting...")
                    .arg(PANEL_CONFIG_NAME) );

        exit(0);
    }
    mProcessNetwork->init(interface, refreshTimeout);


    if( gStreamsConfig.Bool("enabled") ) {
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

}

void Manager::printHelp()
{
    Logger::Color c = Logger::Color::FG_BLUE_BR;

    gLog.print( "Usage:repanel [command]\n"
        "Commands:\n"
        "~~~~~~~~~\n"
        "   channel [id]: Prints chanel info with specified id\n"
        " * client [id]: Prints client info specified id\n"
        "   cls: Clear screen\n"
        "   conf [1...4]: Prints config: 1-channels, 2-groups, 3-panel, 4-streams\n"
        "   edc [id] [0..1]: Enable/disable channel\n"
        "   exit: Quits programs\n"
        "   head: Show/hide header\n"
        "   help: Print this help\n"
        "   pussy: Yet another sweety\n"
        "   restart: Restart Repanel\n"
        "   stream [id]: Print stream info\n"
        "   verb [0..3]: Set verbose level\n"
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
        " * - To be announced", c );
}


void Manager::onCommand(const QString& str)
{
    if( str.isEmpty() ) {
        return;
    }

    QStringList ls = str.split(" ");
    QString cmd = ls.first().toLower();

    gLog.ctrl(0, QString(">%1").arg(str) );
    int argCount = ls.count() - 1;
    QString str1;
    int int1 = 0;

    if( argCount ) {
        str1 = ls.at(1);
        QTextStream(&str1) >> int1;
    }

    if( cmd == "channel" ) {
        if( argCount ) {
            Channel* ch = mChannelManager->channel(int1);
            if( !ch ) {
                gLog.print( QString("Error: Channel with id=%1 not found!").arg(int1) );
                return;
            }
            gLog.print(ch->info());
            return;
        }
    } else if( cmd == "client" ) {

    } else if( cmd == "cls" ) {
        gLog.cuClear();
        gLog.cuExec();
    } else if( cmd == "conf" ) {
        switch(int1) {
        case 1: gLog.print( gChannelsConfig.toString() ); break;
        case 2: gLog.print( gGroupsConfig.toString() ); break;
        case 3: gLog.print( gPanelConfig.toString() ); break;
        case 4: gLog.print( gStreamsConfig.toString() ); break;
        }

    } else if( cmd == "exit" ) {
        qApp->quit();
    } else if( cmd == "head" ) {
        gLog.showHeader(!gLog.isHeader());
    } else if( cmd == "help" ) {
        printHelp();
    } else if( cmd == "net" ) {
        gLog.print( mProcessNetwork->string() );
    } else if( cmd == "pussy" ) {
        gLog.print(gPussy.get(), Logger::Color::FG_RED_BR);
    } else if( cmd == "restart" ) {
        gOS.restartApp();
    } else if( cmd == "verb" ) {
        if( !argCount ) {
            gLog.print( QString("Verbose level=%1").arg(gLog.verboseLevel()) );
        } else {
            gLog.setVerbose(int1);
        }
    } else {
        gLog.print( QString("Unknown command: %1").arg(cmd) );
    }
}

#define DAY_IN_SECONDS (60*60*24)
QString Manager::timeUp()
{
    qint64 sec = mStart.secsTo(QDateTime::currentDateTime());
    qint64 days = sec / DAY_IN_SECONDS;
    sec -= days * DAY_IN_SECONDS;
    QTime t = QTime(0, 0).addSecs(INT(sec));

    return QString("%1d:%2h:%3m:%4s")
            .arg(static_cast<int>(days)).arg(t.hour()).arg(t.minute()).arg(t.second());
}

QString Manager::header(bool isName)
{
    return QString("%1%2 %3 %4")
            .arg(isName ? "Repanel " : "")
            .arg(timeUp())
            .arg(mProcessNetwork->string())
            .arg(mProcessTop->string());
}

QJsonObject Manager::headerJSon()
{
    QJsonObject json;
    json["tm"] = timeUp();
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

    gLog.setHeader(header(true));
}
