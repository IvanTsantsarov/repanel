#include <QCoreApplication>

#include "pussy.h"

#include "manager.h"
#include "server.h"
#include "settings.h"
#include "logger.h"
#include "process_top.h"
#include "channel.h"


#define UPDATE_TIMEOUT 500

Manager::Manager(QObject *parent) : QObject(parent)
{
    mProcessTop = new ProcessTop(this);
    mServerPanel = new Server(this);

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
    // Load channels
    int channelsCount = gChannels.Int("count");
    for( int i = 0; i < channelsCount; i ++) {
        Channel* channel = new Channel(i);
        mChannels[channel->id()] = channel;
    }

    // Load groups
    int groupsCount = gGroups.Int("count");
    for( int i = 0; i < groupsCount; i ++) {
        Group* group = new Group(i);
        mGroups[group->id()] = group;
    }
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
}


void Manager::onCommand(const QString& cmd)
{
    if( cmd.isEmpty() ) {
        return;
    }

    gLog.ctrl(cmd);

    if( cmd == "conf" ) {
        gLog.print( gConf.toString(), Logger::Color::FG_GREEN );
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
