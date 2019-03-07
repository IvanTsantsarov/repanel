#include <QCoreApplication>

#include "manager.h"
#include "macros.h"
#include "os.h"
#include "logger.h"
#include "settings.h"
#include "channel.h"
#include "channel_manager.h"
#include "group.h"
#include "client.h"
#include "user_panel.h"
#include "process_network.h"
#include "pussy.h"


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


#define MANAGER_COMMAND_IF(__cmd__) if( cmd == #__cmd__) {
#define MANAGER_COMMAND_ELSEIF(__cmd__) } else if( #__cmd__ == cmd ) {
#define MANAGER_COMMAND_ELSE } else {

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

    MANAGER_COMMAND_IF(groups)
        ChannelManager::GroupList list = mChannelManager->groups();

        if( list.count() ) {
            gLog.answer( QString("% froups found:").arg(list.count()) );
            foreach( Group* g, list) {
                gLog.answer( g->info() );
            }
        } else {
            gLog.answer( "No groups found!" );
        }
    MANAGER_COMMAND_ELSEIF(channel)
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
                    if( cm()->deleteChannel(int1)) {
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
    MANAGER_COMMAND_ELSEIF(channels)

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

    MANAGER_COMMAND_ELSEIF(client)

        if( argCount ) {
            Client* cl = mChannelManager->client(int1);
            if( !cl ) {
                gLog.answer( QString("Error: Client with id=%1 not found!").arg(int1) );
                return;
            }
            gLog.print(cl->info());
        }

    MANAGER_COMMAND_ELSEIF(clients)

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

    MANAGER_COMMAND_ELSEIF(cls)
        gLog.cuClear();
    MANAGER_COMMAND_ELSEIF(conf)
        switch(int1) {
        case 1: gLog.answer( gChannelsConfig.toString() ); break;
        case 2: gLog.answer( gGroupsConfig.toString() ); break;
        case 3: gLog.answer( gPanelConfig.toString() ); break;
        case 4: gLog.answer( gStreamConfig.toString() ); break;
        }

    MANAGER_COMMAND_ELSEIF(exit)
        qApp->quit();
    MANAGER_COMMAND_ELSEIF(quit)
            qApp->quit();
    MANAGER_COMMAND_ELSEIF(import)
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

    MANAGER_COMMAND_ELSEIF(head)
        gLog.showHeader(!gLog.isHeader());
    MANAGER_COMMAND_ELSEIF(help)
        printHelp();
    MANAGER_COMMAND_ELSEIF(kick)
        if( argCount < 1 ) {
            gLog.answer("Error:Kick is missing client ID.");
        }else if( !mChannelManager->kickClient(int1) ) {
            gLog.answer( QString("Error:Kick client with ID=%1 not found.").arg(int1) );
        }
    MANAGER_COMMAND_ELSEIF(net)
        gLog.answer( mProcessNetwork->string() );
    MANAGER_COMMAND_ELSEIF(pussy)
        gLog.answer(gPussy.get() );
    MANAGER_COMMAND_ELSEIF(restart)
        gOS.restartApp();
    MANAGER_COMMAND_ELSEIF(brexid)
            gOS.restartApp();
    MANAGER_COMMAND_ELSEIF(verb)
        if( !argCount ) {
            gLog.answer( QString("Verbose level=%1").arg(gLog.verboseLevel()) );
        } else {
            gLog.setVerbose(int1);
        }


    MANAGER_COMMAND_ELSEIF(userAdd)
        if( !UserPanel::userAdd(str1.toUtf8(), str2.toUtf8()) ) {
            gLog.error(0, STR2("User added:%2 %3", str1, str2));
        } else {
            gLog.info(0, STR1("User added:%1", str1) );
        }

    MANAGER_COMMAND_ELSEIF(userDel)

        if( !UserPanel::userDel(str1.toUtf8())) {
            gLog.error(0, STR2("%1 %2", cmd, str1));
        }else {
            gLog.info(0, STR1("User deleted:%1", str1) );
        }

    MANAGER_COMMAND_ELSEIF(userLogin)
            if( !UserPanel::userLogin(str1.toUtf8(), str2.toUtf8())) {
                gLog.error(0, "Login incorrect");
            }else {
                gLog.info( 0, STR1("Login \"%1\" OK", str1) );
            }

    MANAGER_COMMAND_ELSE
        gLog.answer( QString("Unknown command: %1").arg(cmd) );
    }
}

