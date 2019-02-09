#include <QCoreApplication>

#include "manager.h"
#include "pussy.h"
#include "server_panel.h"
#include "settings.h"
#include "logger.h"
#include "process_top.h"
#include "process_stream.h"
#include "channel.h"
#include "macros.h"


#define UPDATE_TIMEOUT 500

Manager::Manager(QObject *parent) : QObject(parent)
{
    mStart = QDateTime::currentDateTime();

    mProcessTop = new ProcessTop(this);
    mServerPanel = new ServerPanel(this);

    mStdOut = new QFile;
    mStdOut->open(stdout, QIODevice::ReadOnly);

    connect( &mTimerUpdate, SIGNAL(timeout()), this, SLOT(onUpdate()) );
    mTimerUpdate.start(UPDATE_TIMEOUT);
}

Manager::~Manager()
{
    delete mServerPanel;
    mServerPanel = nullptr;

    delete mProcessTop;
    mProcessTop = nullptr;

    delete mStdOut;
    mStdOut = nullptr;
}

void Manager::init()
{
    mVerbose = gPanelConfig.Int("verbose");

    QFile f(":/res/logo.txt");
    f.open(QIODevice::ReadOnly);
    gLog.print( QString::fromUtf8(f.readAll()), Logger::Color::FG_YELLOW );
    gLog.print("Type \"help\" to see all commands...", Logger::Color::FG_CYAN);

    f.close();

    // Load channels
    int channelsCount = gChannelsConfig.Int("count");
    for( int i = 0; i < channelsCount; i ++) {
        Channel* channel = new Channel(i, mVerbose);
        mChannels[channel->id()] = channel;
    }


    // Load groups
    int groupsCount = gGroupsConfig.Int("count");
    for( int i = 0; i < groupsCount; i ++) {
        Group* group = new Group(i);
        mGroups[group->id()] = group;
    }

    mServerPanel->listen();
}

void Manager::printHelp()
{
    Logger::Color c = Logger::Color::FG_BLUE_BR;

    gLog.print( "Usage:repanel [command]", c );
    gLog.print( "Commands:", c );
    gLog.print( "~~~~~~~~~", c );
    gLog.print( "  conf: Prints initial config file", c );
    gLog.print( "  exit: Quits programs", c );
    gLog.print( "  help: Print this help", c );
    gLog.print( "  pussy: Yet another sweety", c );
    gLog.print( "  top: Show cpu usage and mem free", c );
    gLog.print( "  up: Time up", c );
    gLog.print( "  v [level]: Set verbose level (0..3)", c );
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

void Manager::setVerbose(int v)
{
    mVerbose = v;

    for( ChannelsMap::iterator it = mChannels.begin(); it != mChannels.end(); it ++ ) {
        it.value()->stream()->setVerbose(mVerbose);
    }
}


void Manager::onCommand(const QString& cmd)
{
    if( cmd.isEmpty() ) {
        return;
    }

    gLog.ctrl(cmd);

    if( cmd == "conf" ) {
        gLog.print( gPanelConfig.toString(), Logger::Color::FG_GREEN );
    } else
    if( cmd == "exit" ) {
        QCoreApplication* a = static_cast<QCoreApplication*>(parent());
        a->quit();
    } else
    if( cmd == "help" ) {
        printHelp();
    } else
    if( cmd == "pussy" ) {
        gLog.print(gPussy.get(), Logger::Color::FG_RED_BR);
    } else
    if( cmd == "top" ) {
      gLog.print(mProcessTop->string(), Logger::Color::FG_GREEN);
    } else
    if( cmd == "up" ) {
      gLog.print(timeUp());
    } else {
        qDebug() << "Unknown command: " << cmd;
    }
}

void Manager::onUpdate()
{
    // this muset be replaces with ready read signal

    // check for command
    QByteArray ba = mStdOut->readAll();
    ba.replace('\n', '\0');
    onCommand( QString::fromUtf8( ba ) );
}
