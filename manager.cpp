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
        mServerPanel->listen();
    } else {
        gLog.warning(0, QString("Panel HTTP server disabled from %1").arg(PANEL_CONFIG_NAME) );
    }

}

void Manager::printHelp()
{
    Logger::Color c = Logger::Color::FG_BLUE_BR;

    gLog.print( "Usage:repanel [command]", c );
    gLog.print( "Commands:", c );
    gLog.print( "~~~~~~~~~", c );
    gLog.print( "   channel [id]: Prints chanel info with specified id", c );
    gLog.print( " * client [id]: Prints client info specified id", c );
    gLog.print( "   cls: Clear screen", c );
    gLog.print( "   conf [1...4]: Prints config: 1-channels, 2-groups, 3-panel, 4-streams", c );
    gLog.print( "   edc [id] [0..1]: Enable/disable channel", c );
    gLog.print( "   exit: Quits programs", c );
    gLog.print( "   head: Print panel header info", c );
    gLog.print( "   help: Print this help", c );
    gLog.print( "   pussy: Yet another sweety", c );
    gLog.print( "   restart: Restart Repanel", c );
    gLog.print( "   stream [id]: Print stream info", c );
    gLog.print( "   verb [0..3]: Set verbose level", c );
    gLog.print( "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~", c );
    gLog.print( " * - To be announced", c );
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
                qDebug() << QString("Error: Channel with id=%1 not found!").arg(int1);
                return;
            }

            gLog.print(ch->info());
            return;
        }
    } else if( cmd == "cls" ) {
        QString str;
        for( int i = 0; i < 100; i ++ ) {
            str += "\n\n\n\n\n\n\n\n\n\n\n\n\n\n";
        }
        gLog.print(str);
    } else if( cmd == "conf" ) {
        gLog.print( gPanelConfig.toString(), Logger::Color::FG_GREEN );
    } else if( cmd == "exit" ) {
        qApp->quit();
    } else if( cmd == "head" ) {
        gLog.print( QString("%1 %2 %3")
                    .arg(timeUp())
                    .arg(mProcessNetwork->string())
                    .arg(mProcessTop->string()) );
    } else if( cmd == "help" ) {
        printHelp();
    } else if( cmd == "net" ) {
        gLog.print( mProcessNetwork->string() );
    } else if( cmd == "pussy" ) {
        gLog.print(gPussy.get(), Logger::Color::FG_RED_BR);
    } else if( cmd == "restart" ) {
        gOS.restartApp();
    } else if( cmd == "top" ) {
        gLog.print(mProcessTop->string(), Logger::Color::FG_GREEN);
    } else if( cmd == "verb" ) {
        if( !argCount ) {
            gLog.print( QString("Verbose level=%1").arg(gLog.verboseLevel()) );
        } else {
            gLog.setVerbose(int1);
        }
    } else {
        qDebug() << "Unknown command: " << cmd;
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
            .arg(days).arg(t.hour()).arg(t.minute()).arg(t.second());
}

void Manager::onUpdate()
{
    // this muset be replaces with ready read signal

    // check for command
    QByteArray ba = mStdOut->readAll();
    ba.replace('\n', '\0');
    onCommand( QString::fromUtf8( ba ) );
}
