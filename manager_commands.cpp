#include <QCoreApplication>
#include <QDir>
#include <unistd.h>

#include "retest/common_defs.h"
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
#include "system_info.h"
#include "tools.h"
#include "server_panel.h"
#include "compress.h"

#define TERM_ARGS_COUNT 5

#define CAT_FILE_MAX_SIZE 1024*1024

const QString Manager::gCommandsText =
        "Usage:repanel [command]\n"
                         "Commands:\n"
                         "~~~~~~~~~\n"
                         "   {$}cat <file path>{@}: Prints file content.\n"
                         "   {$}cd <dir>{@}: Change current directory.\n"
                         "   {$}channel [id] [on|off|del]{@}: Prints channel info with specified id.\n"
                         "                              if switch it ON or OFF or DELETES it, than it\n"
                         "                              will save the channels config file\n"
                         "   {$}channels [groupId]/[save]{@}: Prints channels from specified group id or\n"
                         "                              saves all channels.\n"
                         "   {$}client [id]{@}: Prints client info for specified id\n"
                         "   {$}clients [channelId]{@}: Prints all clients from specified channel with an id.\n"
                         "   {$}cls{@}: Clear screen\n"
                         "   {$}comp{@}: Generate compress file from the site directory to be ready for the new build.\n"
                         "   {$}conf <1..4>[reset]{@}: Prints config: 1-channels, 2-groups, 3-panel, 4-streams.\n"
                         "                              Reset will overwrite current config with the default one.\n"
                         "   {$}cpu{@}: List available CPUs\n"
        // #ifdef QT_DEBUG
                         "   {$}deflate [dir]{@}: Unpack compressed web code into specified directory or in\n"
                         "                             'site' directory if not specified.\n"
        // #endif
                         "   {$}exit{@}: Stops this server.\n"
                         "   {$}export [file path] [channel id]{@}: Export channels for the specified group into\n"
                         "                              m3u file with the specified path. If group is not specified,\n"
                         "                              all channels from all groups will be exported. Extension to the file name\n"
                         "                              will be added automaticaly!\n"
                         "   {$}groups{@}: Print all groups.\n"
                         "   {$}import [ovr] <file path>{@}: Import m3u input channels list. if \"ovr\" is the\n"
                         "                               first argument - current channels list will \n"
                         "                               be overwritten.\n"
        // #ifdef QT_DEBUG
                         "   {$}inflate [dir]{@}: Inflate site from specified directory into fat file 'site.comp'.\n"
                         "                               Restart repanel to load the site from this file.\n"
        // #endif
                         "   {$}head [c|m|r|g|b|w|*]{@}: Show/hide the header if 2nd parameter is empty.\n"
                         "                               2nd parameter is the color of the head's background.\n"
                         "                               \"*\" randomizes the color.\n"
                         "   {$}hw{@}: List available hardware (cpu + vga + mem + netint commands)"
                         "   {$}help{@}: Print this help.\n"
                         "   {$}kick [clientId]{@}: Disconnect client with specified id.\n"

                         "   {$}log [diweac|*] [dcvlt|*] [verbose level]{@}: Print current log. First param are type filter flags:\n"
                         "                                Debug, Info, Warning, Error, Assert, Command and * for all.\n"
                         "                                Second param is what to show from each message line:\n"
                         "                                d-Data, c-Time, v-Verbose, l-Line number, t - Type and * - a;;.\n"
                         "                                Last parameter is filter verbose level. Zero will show all messages.\n"
                         "   {$}ls [n|s|t|d]{@}: List current directory. Sort by Name (n), Size (s), Type (t), Date (d). \n"
                         "   {$}mem{@}: Show memory info.\n"
                         "   {$}netint{@}: List Netint devices.\n"
                         "   {$}pwd{@}: Print current directory.\n"
                         "   {$}r{@}: Repeat last command\n"
                         "   {$}restart [all]{@}: Restart this server. If 'all' specified - restart the machine.\n"
                         "   {$}retest{@}: export streams file for retest in file.\n"
                         "   {$}useradd [name] [pass]{@}: Add user with specified name and password.\n"
                         "   {$}userdel [name]{@}: Delete user with specified name.\n"
                         "   {$}userlogin [name] [pass]{@}: Test user login with specified name and password.\n"
                         "   {$}users{@}: Print web users info.\n"
                         "   {$}verb [0..3]{@}: Set verbose level.\n"
                         "   {$}vga{@}: List available VGAs.\n"
                         "   {$}who{@}: Prints current user name.\n";

void Manager::printHelp()
{
    QString helpStr = gCommandsText;

    if( !gLog.isModern() ) {
        helpStr.replace("{$}", "");
        helpStr.replace("{@}", "");
    } else {

        bool isOdd = true;
        int index = helpStr.indexOf("{$}");
        QString colCmd0 = gLog.makeColorString(Logger::Color::FG_YELLOW);
        QString colInf0 = gLog.makeColorString(Logger::Color::FG_CYAN);

        QString colCmd1 = gLog.makeColorString(Logger::Color::FG_YELLOW_BR);
        QString colInf1 = gLog.makeColorString(Logger::Color::FG_CYAN_BR);


        for( ; index > 0; index = helpStr.indexOf("{$}", index)) {
            QString col;

            col = isOdd ? colCmd1 : colCmd0;
            helpStr = helpStr.replace(index, 3, col);

            index = helpStr.indexOf("{@}", index);

            col = isOdd ? colInf1 : colInf0;
            helpStr = helpStr.replace(index, 3, col);

            isOdd = !isOdd;
        }


        // helpStr.replace("{$}", gLog.makeColorString(Logger::Color::FG_YELLOW_BR));
        // helpStr.replace("{@}", gLog.makeColorString(Logger::Color::FG_YELLOW));
    }

    gLog.answer(helpStr);
}


void Manager::parseCommands()
{
    // QRegExp expDesired("(?<=\\[)(.*?)(?=\\])");

    QString txt = gCommandsText;
    int start = txt.indexOf("{$}");
    while( 0 <= start ) {
        start += 3;
        int end = txt.indexOf("{@}", start);
        QString cmdStr = txt.mid(start, end - start);
        end += 4;
        start = txt.indexOf("{$}", end);
        QString help = txt.mid(end, 0 > start ? -1 : start - end ).trimmed();
        help.remove('\n');
        Cmd cmd;
        QStringList helpList = help.trimmed().split(' ');
        helpList.removeAll("");
        cmd.mHelp = helpList.join(' ');
        cmd.mParamsDesired = Tools::extractBetween(cmdStr, '[', ']');
        cmd.mParamsMandatory = Tools::extractBetween(cmdStr, '<', '>');
        int spacePos = cmdStr.indexOf(' ');
        QString cmdPure = 0 <= spacePos ? cmdStr.mid(0, spacePos) : cmdStr;
        mCommands[cmdPure] = cmd;
    }

    mCommandsCurrrentIt = mCommands.end();
}

#define MANAGER_COMMAND_IF(__cmd__) if( cmd == #__cmd__) {
#define MANAGER_COMMAND_ELSEIF(__cmd__) } else if( #__cmd__ == cmd ) {
#define MANAGER_COMMAND_ELSEIF2(__cmd__, __arg__) } else if( #__cmd__ == cmd &&  #__arg__ == argStr[0]) {

#define MANAGER_COMMAND_ELSE } else {

void Manager::onCommand(QString str)
{
    str = str.trimmed();

    if( str.isEmpty() ) {
        return;
    }


    bool isValidCommand = true;

    str = str.toLower();

    if( str == "r" ) {
        str = mLastCommand;
    } else {
        mLastCommand = str;
    }

    QStringList ls;
    QString cmd;

    QString argStr[TERM_ARGS_COUNT];
    int argInt[TERM_ARGS_COUNT] = { 0 };
    int argCount = 0;

    // parse command and args
    ls = str.split(" ");
    cmd = ls.first();

    gLog.cmd( str );

    argCount = ls.count() - 1;
    if( argCount > TERM_ARGS_COUNT ) {
        argCount = TERM_ARGS_COUNT;
    }

    for( int i = 0; i < argCount; i ++ ) {
            argStr[i] = ls[i+1];
            argInt[i] = argStr[i].toInt();
    }



    MANAGER_COMMAND_IF(groups)
        ChannelManager::GroupList list = mChannelManager->groups();

        if( list.count() ) {
            gLog.answer( QString("% groups found:").arg(list.count()) );
            foreach( Group* g, list) {
                gLog.answer( g->info() );
            }
        } else {
            gLog.answer( "No groups found!" );
        }
    MANAGER_COMMAND_ELSEIF(channel)
        if( argCount ) {
            Channel* ch = mChannelManager->channel(argInt[0]);
            if( !ch ) {
                gLog.answer( QString("Error: Channel with id=%1 not found!").arg(argInt[0]) );
                return;
            }

            if( argCount == 1) {
                gLog.print(ch->info());
            } else {
                if( argStr[1] == "on" ) {
                    if( ch->isEnabled() ) gLog.answer( QString("Channel %1 is already ON").arg(argInt[0]) );
                    else mChannelManager->enableChannel(ch->id(), true);
                } else if( argStr[1] == "off" ) {
                    if( !ch->isEnabled() ) gLog.answer( QString("Channel %1 is already OFF").arg(argInt[0]) );
                    else mChannelManager->enableChannel(ch->id(), false);
                } else if( argStr[1] == "del" ) {
                    if( cm()->deleteChannel(argInt[0])) {
                        gLog.answer( QString("Channel %1 deleted").arg(argInt[0]) );
                    } else {
                        gLog.answer( QString("Error: Channel not deleted").arg(argInt[0]) );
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

            if( argStr[0] == "save") {
                mChannelManager->save();
                gLog.info( 0, QString("%1 shannels saved.").arg(mChannelManager->channelsCount()) );
                return;
            }
            groupId = argInt[0];
        }

        ChannelManager::ChannelList list = mChannelManager->channelsFromGroup(groupId);
        gLog.answer( groupId < 0 ? STR1("All channels (%1):", list.count() ) : STR2("Found %2 hhannels from group %1:", groupId, list.count()) );

        foreach(Channel* ch, list) {
            gLog.answer( STR2("== Channel %1 (%2) ==", ch->name(), ch->id()) );
            gLog.answer( ch->info() );
        }

    MANAGER_COMMAND_ELSEIF(client)

        if( argCount ) {
            Client* cl = mChannelManager->client(argInt[0]);
            if( !cl ) {
                gLog.answer( QString("Error: Client with id=%1 not found!").arg(argInt[0]) );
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
                       : QString("Found %1 clients for channel %1:").arg(list.count()).arg(argInt[0]) );

        foreach(Client* cl, list) {
            gLog.answer( cl->info() );
        }

    MANAGER_COMMAND_ELSEIF(cls)
        gLog.cuClear();
    MANAGER_COMMAND_ELSEIF(conf)
        if( argCount < 1) {
            gLog.answer("Missing argument");
            return;
        }

        if( argStr[0] == "reset") {
            gChannelsConfig.restore(true);
            gGroupsConfig.restore(true);
            gPanelConfig.restore(true);
            gStreamConfig.restore(true);
            gLog.answer("All configs restored to default.");
            return;
        }


        bool isReset = argCount > 1 && argStr[1] == "reset";
        QString configName;
        switch(argInt[0]) {
        case 1: if( isReset ) { gChannelsConfig.restore(true); configName = gChannelsConfig.name(); }
                else
                gLog.answer( gChannelsConfig.toString() );
            break;
        case 2: if( isReset ) { gGroupsConfig.restore(true);  configName = gGroupsConfig.name(); }
                else
                gLog.answer( gGroupsConfig.toString() );
            break;

        case 3: if( isReset ) { gPanelConfig.restore(true); configName = gPanelConfig.name(); }
                else
                gLog.answer( gPanelConfig.toString() );
            break;

        case 4: if( isReset ) { gStreamConfig.restore(true);  configName = gStreamConfig.name(); }
                else
                gLog.answer( gStreamConfig.toString() );
            break;
        default:
                gLog.answer("Error! Choose config id from: 1-channels, 2-groups, 3-panel, 4-streams.");
                return;
        }

        gLog.answer(STR1("%1 restored to default", configName));

    MANAGER_COMMAND_ELSEIF(exit)
        gLog.answer("Bye!");
#ifdef CONSOLE_READER
        gConsoleReader.bye();
        while( gConsoleReader.isRunning() );
#endif
        qApp->quit();

    MANAGER_COMMAND_ELSEIF(import)
        if( argStr[0].isEmpty() ) {
            gLog.answer("Error: path is empty");
            return;
        }

        QString path;

        bool isOverwrite;
        if( argCount > 1 ) {
            if( argStr[0] != "ovr") {
                gLog.answer("First argument can be only \"ovr\"! ");
                return;
            }

            isOverwrite = true;
            path = argStr[1];
        }else {
            isOverwrite = false;
            path = argStr[0];
        }

        bool isOk = true;

        if( !QFile::exists(path)) {
            gLog.answer( STR1("File %1 doesn't exists!", path) );
            return;
        }

        QString data = Tools::fileReadAll(path, &isOk);

        if( !isOk) {
            gLog.answer( STR1("Error reading %1!", path) );
            return;
        }

        if( !mChannelManager->importM3u(data, isOverwrite) ) {
            gLog.error( 0, STR1("Error importing %1", path) );
        }
    MANAGER_COMMAND_ELSEIF(export)

        QString path;
        int groupId = -1;
        if( argStr[0].isEmpty() ) {
            path = "export.m3u";
        }else {
            path = STR1( argStr[0], ".m3u" );
        }

        if( !argStr[1].isEmpty()) {
            bool isOk = false;
            groupId = argStr[1].toInt(&isOk);
            if( !isOk ) {
                gLog.answer("\"%1\" is not a valid group id!");
                return;
            }

            Group* group = mChannelManager->group(groupId);
            if( nullptr == group ) {
                gLog.answer("Group with such id doesn't exist!");
                return;
            }
        }

        QString str = mChannelManager->exportM3u(groupId, true, false);

        if( !Tools::fileWrite(path, str.toLatin1(), false) ) {
            gLog.error(1, STR1("Writing file '%1'", path) );
        }else {
            gLog.answer(STR1("File %1 saved!", path));
        }

    MANAGER_COMMAND_ELSEIF(cat)
        if( argStr[0].isEmpty() ) {
            gLog.answer("Path to file must not be empty!");
            return;
        }

        if( !QFile::exists(argStr[0]) ) {
            gLog.answer("File not exists!");
            return;
        }

        QFileInfo fi(argStr[0]);

        if( fi.size() > CAT_FILE_MAX_SIZE) {
            gLog.answer(STR2("Max allowed size is %1. File is %2.",
                             Tools::ebibytesString(CAT_FILE_MAX_SIZE),
                             Tools::ebibytesString(fi.size())));
            return;
        }

        bool isOk = false;
        QByteArray ba = Tools::fileReadAll(argStr[0], &isOk);
        if( !isOk ) {
            gLog.answer(STR1("Error reading file '%1'!", argStr[0]));
            return;
        }

        QString content = QString::fromLatin1(ba);

        gLog.answer(content);

    MANAGER_COMMAND_ELSEIF(head) {
        if( argStr[0].isEmpty() ) {
            gLog.showHeader(!gLog.isHeader());
            gLog.answer( STR1("Header is %1.", gLog.isHeader() ? "on" : "off"));
            return;
        }

        Logger::Color col;
        if( argStr[0] == "y" ) { col = Logger::Color::BG_YELLOW_BR; }else
        if( argStr[0] == "c" ) { col = Logger::Color::BG_CYAN_BR; }else
        if( argStr[0] == "m" ) { col = Logger::Color::BG_MAGENTA_BR; }else
        if( argStr[0] == "r" ) { col = Logger::Color::BG_RED_BR; }else
        if( argStr[0] == "g" ) { col = Logger::Color::BG_GREEN_BR; }else
        if( argStr[0] == "b" ) { col = Logger::Color::BG_BLUE_BR; }else
        if( argStr[0] == "w" ) { col = Logger::Color::BG_WHITE_BR; }else
        if( argStr[0] == "*" ) { col = (Logger::Color)(((int)Logger::Color::BG_RED_BR) +
                                                       qRound(Tools::rnd(0.0f, 1.0f) * 7.0f) );}
        else {
            gLog.answer(STR1(" \'%1' is invalid color value.", argStr[0]));
            return;
        }

        gLog.setHeaderColor(col);

    }
    MANAGER_COMMAND_ELSEIF(help)
        printHelp();
    MANAGER_COMMAND_ELSEIF(kick)
        if( argCount < 1 ) {
            gLog.answer("Error:Kick is missing client ID.");
        }else if( !mChannelManager->kickClient(argInt[0]) ) {
            gLog.answer( QString("Error:Kick client with ID=%1 not found.").arg(argInt[0]) );
        }
    MANAGER_COMMAND_ELSEIF(pwd)
            gLog.answer(QDir::currentPath());
    MANAGER_COMMAND_ELSEIF(net)
        gLog.answer( mSystemInfo->stringNetwork() );
    MANAGER_COMMAND_ELSEIF2(restart, all)
        gOS.restart();
    MANAGER_COMMAND_ELSEIF(restart)
        gOS.restartApp();
    MANAGER_COMMAND_ELSEIF(retest)
            cm()->exportOutputsFile(RETEST_STREAMS_FILE);
    MANAGER_COMMAND_ELSEIF(brexid)
            gOS.restartApp();
    MANAGER_COMMAND_ELSEIF(verb)
        if( !argCount ) {
            gLog.answer( QString("Verbose level=%1").arg(gLog.verboseLevel()) );
        } else {
            gLog.setVerbose(argInt[0]);
        }


    MANAGER_COMMAND_ELSEIF(useradd)
        if( !UserPanel::userAdd(argStr[1].toUtf8(), Tools::hash(argStr[2].toUtf8())) ) {
            gLog.error(0, STR2("User NOT added:%1 %2", argStr[1], argStr[2]));
        } else {
            gLog.info(0, STR1("User added:%1", argStr[1]) );
        }

    MANAGER_COMMAND_ELSEIF(userdel)

        if( !UserPanel::userDel( argStr[1].toUtf8())) {
            gLog.error(0, STR2("User NOT deleted: %1", cmd, argStr[1]));
        }else {
            gLog.info(0, STR1("User deleted:%1", argStr[1]) );
        }

    MANAGER_COMMAND_ELSEIF(userlogin)
            if( !UserPanel::userLogin(argStr[1].toUtf8(), Tools::hash(argStr[2].toUtf8())) ) {
                gLog.error( 0, STR1("Login incorrect %1", argStr[1]) );
            }else {
                gLog.info( 0, STR1("Login \"%1\" OK", argStr[1]) );
            }
    MANAGER_COMMAND_ELSEIF(users)
    {
        gLog.answer( "Accounts:" );
        gLog.answer( UserPanel::userInfo() );
        gLog.answer( "Current users:" );
        gLog.answer( mServerPanel->usersInfo() );
    }
    MANAGER_COMMAND_ELSEIF(deflate)
    {
// #ifdef QT_DEBUG
        QString dir = argCount ? argStr[0] : SITE_DIR;

        if( !mServerPanel->site()->dumpFAT(dir) ) {
            gLog.error( 0, STR1("Error dumping site into dir '%1'", dir) );
        } else {
            gLog.info(0, STR1("Site dumped into dir:%1", dir) );
        }
// #endif
    }
    MANAGER_COMMAND_ELSEIF(inflate)
    {
// #ifdef QT_DEBUG
        QString dir = argCount ? argStr[0] : SITE_DIR;

        if( !mServerPanel->site()->loadFAT(dir, SITE_FILE) ) {
            gLog.error( 0, STR1("Error loading site from dir '%1'. Fat file not generated!", dir) );
        } else {
            gLog.info(0, STR1("Site loaded from:%1", dir) );
        }
// #endif
    }
    MANAGER_COMMAND_ELSEIF(cd)
    {
        if( argStr[0].isEmpty()) {
            gLog.answer("Directory name must be specified!");
            return;
        }

        QDir::setCurrent(argStr[0]);
        gLog.answer(STR1( "Dir changed to:%1", QDir::currentPath() ));
    }

    MANAGER_COMMAND_ELSEIF(ls)
    {
        QDir::SortFlags sort = QDir::Unsorted;

        if( argStr[0].isEmpty() ) {
            argStr[0] = "t";
        }

        if( "n" == argStr[0] ) {
            sort = QDir::Name;
        }else
        if( "t" == argStr[0] ) {
            sort = QDir::Type;
        }else
        if( "s" == argStr[0] ) {
            sort = QDir::Size;
        }else
        if( "d" == argStr[0] ) {
            sort = QDir::Time;
        }else {
            gLog.answer("Wrong sorting flag.");
            return;
        }


        QFileInfoList list = QDir::current().entryInfoList(QStringList(),
                                                           QDir::AllEntries | QDir::NoDotAndDotDot,
                                                           QDir::DirsFirst | sort );


        QString border = Tools::multiply( u8"\u2500", 37 );
        gLog.print(border, Logger::Color::FG_YELLOW_BR );
        gLog.print(("Size      Mod(h:m d.m.y)   Name"), Logger::Color::FG_YELLOW_BR );
        gLog.print(border, Logger::Color::FG_YELLOW_BR );

        foreach( const QFileInfo& fi, list) {
            QString name = fi.suffix().isEmpty() ? fi.baseName()
                                                 : STR2("%1.%2", fi.baseName(), fi.suffix());

            if( fi.isDir() ) {
                QFileDevice::Permissions all = fi.permissions();
                uint16_t flag = QFileDevice::ReadOwner;

                char perm[12];
                char symbol = 'r';
                int index = 0;
                while( flag ) {
                    perm[index++] = all & flag ? symbol : '-';

                    if( 'r' == symbol ){ symbol = 'w'; }
                    else
                    if( 'w' == symbol ){ symbol = 'e'; }
                    else {symbol = 'r';}

                    flag >>= 1;

                    if( (index % 3) == 0) {
                        flag >>= 1;
                    }
                }

                gLog.print( STR2("            %1   [%2]", perm, name ), Logger::Color::FG_BLUE_BR );
            }else {

                gLog.print( Tools::ebibytesString(fi.size()), Logger::Color::FG_BLUE_BR, Logger::Color::BG_DEFAULT, false );
                gLog.setLinePos(11);

                gLog.print(fi.lastModified().toString("hh:mm dd.MM.yy"), Logger::Color::FG_WHITE_BR, Logger::Color::BG_DEFAULT, false);
                gLog.setLinePos(28);

                if( fi.isExecutable() ) {
                    gLog.print( name, Logger::Color::FG_GREEN_BR );
                }else
                if( fi.isHidden() ) {
                    gLog.print( name, Logger::Color::FG_BLACK_BR );
                }else
                if( fi.isSymLink() ) {
                    gLog.print( STR1("@%1", name ), Logger::Color::FG_CYAN );
                }
                else{
                    gLog.print( name, Logger::Color::FG_WHITE );
                }
            }
        }

        gLog.print(border, Logger::Color::FG_YELLOW_BR );
        gLog.print( STR1("Found %1 items in the directory.", list.size()), Logger::Color::FG_WHITE );
    }
    MANAGER_COMMAND_ELSEIF(log)
    {
        unsigned int flags = 0;

        if( argStr->isEmpty() ) {
            flags = Logger::FLAG_WARN | Logger::FLAG_ERRO;
        }else
        if( argStr[0] == "*") {
            flags = Logger::FLAG_ALL;
        }else {
            if( argStr[0].indexOf('d') >= 0 ) flags |= Logger::FLAG_DEBG;
            if( argStr[0].indexOf('i') >= 0 ) flags |= Logger::FLAG_INFO;
            if( argStr[0].indexOf('w') >= 0 ) flags |= Logger::FLAG_WARN;
            if( argStr[0].indexOf('e') >= 0 ) flags |= Logger::FLAG_ERRO;
            if( argStr[0].indexOf('a') >= 0 ) flags |= Logger::FLAG_ASSE;
            if( argStr[0].indexOf('c') >= 0 ) flags |= Logger::FLAG_COMD;
        }

        bool isDate, isTime, isVerbose, isLineNum, isType;
        isDate = isTime = isVerbose = isLineNum = isType = false;

        if( !argStr[1].isEmpty() ) {
            if( argStr[1] == "*" ) {
                isDate = isTime = isVerbose = isLineNum = isType = true;
            }else {
                isDate = argStr[1].indexOf('d') >= 0;
                isTime = argStr[1].indexOf('c') >= 0;
                isVerbose = argStr[1].indexOf('v') >= 0;
                isLineNum = argStr[1].indexOf('l') >= 0;
                isType = argStr[1].indexOf('t') >= 0;
            }

        }else {
            isTime = isLineNum = isType = true;
        }

        int verb = 0;

        if( !argStr[2].isEmpty() ) {
            verb = argInt[2];
        }

        gLog.flush();
        QFile* f = gLog.file();
        f->reset();
        QString line = f->readLine();
        int lineNum = 1;
        while( !line.isEmpty() ) {
            char charType = line[21].toLatin1();
            Logger::Type type = (Logger::Type) charType;
            Logger::TypeFlag flag = Logger::typeToFlag(type);

            if( flag & flags ) {
                int v = line[19].toLatin1() - '0';
                if( v <= verb) {
                    QString date = line.mid(1, 8);
                    QString time = line.mid(10, 8);
                    QString txt = line.mid(23);
                    txt.remove('\n');

                    bool isOdd = lineNum % 2;

                    if( isLineNum ) {
                        gLog.print( STR1("%1 ",lineNum), isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE, Logger::Color::BG_DEFAULT, false );
                    }


                    if( isTime ) {
                        gLog.print( time, isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE, Logger::Color::BG_DEFAULT, false );
                    }

                    if( isDate ) {
                        gLog.print( date, isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE, Logger::Color::BG_DEFAULT, false );
                    }

                    if( isVerbose ) {
                        gLog.print( STR1(" (%1)",v), isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE, Logger::Color::BG_DEFAULT, false );
                    }

                    if( isType ) {
                        gLog.print( STR1(" %1:", QString(charType)), isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE, Logger::Color::BG_DEFAULT, false );
                    }


                    Logger::Color col;

                    switch(type) {
                    case Logger::Type::DEBG : col = isOdd ? Logger::Color::FG_CYAN_BR : Logger::Color::FG_CYAN; break;
                    case Logger::Type::WARN : col = isOdd ? Logger::Color::FG_YELLOW_BR : Logger::Color::FG_YELLOW; break;
                    case Logger::Type::ERRO : col = isOdd ? Logger::Color::FG_RED_BR : Logger::Color::FG_RED; break;
                    case Logger::Type::ASSE : col = isOdd ? Logger::Color::FG_MAGENTA_BR : Logger::Color::FG_MAGENTA; break;
                    case Logger::Type::COMD : col = isOdd ? Logger::Color::FG_GREEN_BR : Logger::Color::FG_GREEN; break;
                    default:
                        col = isOdd ? Logger::Color::FG_WHITE_BR : Logger::Color::FG_WHITE;
                        break;
                    }

                    gLog.print( txt, col );
                    lineNum ++;
                }
            }


            // gLog.print(line);
            line = f->readLine();
        }

        gLog.answer(STR1("Found %1 log messages", lineNum-1));
    }
    MANAGER_COMMAND_ELSEIF(who)
    {
        // Using std::string causing library errors!!!!
        char* username = getlogin();
        gLog.answer(QString::fromLatin1(username));
    }
    //////////////////////////////////////////////////////////////////////////
    // Command for disection of the resources in the executable file
    // disect /home/ijh/repanel_momo/repanel_momo 5d900 bdd12
    // but first get 5d900 and bdd12 (offset and lenght) with "elfread -s"
    // rodata segment
    //////////////////////////////////////////////////////////////////////////
    MANAGER_COMMAND_ELSEIF(disect)
    {

        QString path = argStr[0];

        if( path.isEmpty()) {
            gLog.answer("Use 'readelf -S repanel' to find 'qt_resource_data' and use like:\ndisect <file path> <offset in hex> <size in hex>.");
            return;
        }


        QString offsetStr = argStr[1];
        QString szStr = argStr[2];

/*
        QString readelfStr;
        if( !gOS.runShellCmd( STR1("readelf -s %1", path), 0, &readelfStr) ) {
            gLog.answer("Error running readelf. Is it installed?");
            return;
        }

*/
        bool isOk = false;

        uint32_t offset = offsetStr.toInt(&isOk, 16);
        if( !isOk) {
            gLog.answer("Offset is not a valid hexadecimal value.");
            return;
        }

        uint32_t segmentSize = szStr.toInt(&isOk, 16);
        if( !isOk) {
            gLog.answer("Size is not a valid hexadecimal value.");
            return;
        }

        if( !Tools::fileExists(path)) {
            gLog.answer(STR1("Cannot find file %1", path));
            return;
        }


        QFile srcFile(path);

        if( !srcFile.open(QIODevice::ReadOnly) ) {
            gLog.answer(STR1("Error opening file %1", path));
            return;
        }

        if( !srcFile.seek(offset)) {
            gLog.answer(STR1("Error going on position 0x%1", offset));
            return;
        }

        QByteArray src = srcFile.read(segmentSize);

        int index = 0;
        int pos = 0;
        while(pos < src.size()) {

            QByteArray ba = src.mid(pos, 4);

            uint32_t ba0 = (uint8_t)ba[0];
            uint32_t ba1 = (uint8_t)ba[1];
            uint32_t ba2 = (uint8_t)ba[2];
            uint32_t ba3 = (uint8_t)ba[3];
            uint32_t chunkSize = ba0 << 24 | ba1 << 16 | ba2 << 8 | ba3;

            pos += 4;
            QByteArray chunk = src.mid(pos, chunkSize);
            QString dstFileName = STR1("%1.bin", index++);
            if( !Tools::fileWrite(dstFileName, chunk) ) {
                gLog.answer(STR1("Error writing file %1", dstFileName));
                return;
            }
            pos += chunkSize;
        }

        gLog.answer( STR1("Created %1 bin files.", index) );

    }
    MANAGER_COMMAND_ELSEIF(comp)
    {
        Compress c;

        QDir dir(SITE_DIR);
        if( !dir.exists() ) {
            gLog.answer("Site directory doesn't exists.");
            return;
        }

        QFile f(SITE_FILE);
        QString action = f.exists() ? "Overwriting" : "Creating";

        gLog.answer( STR3("%1 %2 => %4", action, SITE_DIR, SITE_FILE) );

        if( c.inflateInFile( SITE_DIR, SITE_FILE, true) ){
            gLog.answer("Compession file created and loaded.");
        }else {
            gLog.error(3, "Compession file creation error.");
        }

    }
    MANAGER_COMMAND_ELSEIF(vga)
    {
        QStringList ls = mSystemInfo->listVGAs();
        gLog.answer(ls.join("\n"));
        gLog.answer(STR1("%1 VGAs found.", ls.count()));
    }
    MANAGER_COMMAND_ELSEIF(cpu)
    {
        QStringList ls = mSystemInfo->listCPUs();
        gLog.answer(ls.join("\n"));
        gLog.answer(STR1("%1 CPUs found.", ls.count()));
    }
    MANAGER_COMMAND_ELSEIF(netint)
    {
        QStringList ls = mSystemInfo->listNetint();
        gLog.answer(ls.join("\n"));
        gLog.answer(STR1("%1 Netint cards found.", ls.count()));
    }
    MANAGER_COMMAND_ELSEIF(mem)
    {
        gLog.answer( STR1("%1", Tools::ebibytesString(gOS.memAll())) );
    }
    MANAGER_COMMAND_ELSEIF(hw)
    {
        gLog.answer("CPU:");
        QStringList ls1 = mSystemInfo->listCPUs();
        gLog.answer(ls1.join("\n"));
        gLog.answer(STR1("%1 CPUs found.", ls1.count()));

        gLog.answer( STR1("Memory: %1", Tools::ebibytesString(gOS.memAll())) );

        gLog.answer("VGA:");
        QStringList ls2 = mSystemInfo->listVGAs();
        gLog.answer(ls2.join("\n"));
        gLog.answer(STR1("%1 VGAs found.", ls2.count()));

        gLog.answer("Netint:");
        QStringList ls3 = mSystemInfo->listNetint();
        gLog.answer(ls3.join("\n"));
        gLog.answer(STR1("%1 Netint cards found.", ls3.count()));
    }
    MANAGER_COMMAND_ELSEIF(test)
    {
        Tools::xmlToJson(SITE_DIR "/presets.xml", SITE_DIR "/presets.json");
        gLog.answer("Presets json generated!");
    }
    MANAGER_COMMAND_ELSE
        gLog.answer( QString("Unknown command: %1").arg(cmd) );

        QStringList cmds = mCommands.keys();
        QString desiredCmd;
        int similar = 0;
        foreach( QString c, cmds) {
            int s = Tools::similarity(c, cmd);
            if( s > similar) {
                similar = s;
                desiredCmd = c;
            }
        }

        if( similar > 50 ) {
            gLog.answer( QString("Do you mean '%1'?").arg(desiredCmd) );
        }

        isValidCommand = false;
    }

    if( isValidCommand ) {
        mCommandsUsed.append(str);
        mCommandsUsedIndex = -1;
    }
}

