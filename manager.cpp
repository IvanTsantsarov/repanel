#include <QDir>
#include <QCoreApplication>
#include <QNetworkInterface>
#include <QCryptographicHash>

#include "manager.h"
#include "process.h"
#include "version.h"
#include "server_panel.h"
#include "server_stream.h"
#include "settings.h"
#include "tools.h"
#include "logger.h"
#include "system_info.h"
#include "channel_manager.h"
#include "macros.h"
#include "os.h"
#include "uptime.h"
#include "user_panel.h"
#include "exit_codes.h"


#define UPDATE_TIMEOUT 500

Manager::Manager(QObject *parent) : QObject(parent)
{
    mUpTime = new UpTime;

    mChannelManager = new ChannelManager;

    mSystemInfo = new SystemInfo(mChannelManager, this);

    mServerPanel = new ServerPanel(this);
    mServerStream = new ServerStream(mChannelManager, this);

    mStdOut = new QFile;
    mStdOut->open(stdout, QIODevice::ReadWrite);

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
    parseCommands();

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

    gLog.answer(printNetworkInterfaces());

    int usersCount = UserPanel::userInit();
    gLog.answer( STR1("* Loaded %1 users", usersCount) );
    gLog.answer( STR2( "Qt version is:%1(%2)", QT_VERSION_STR, QT_VERSION ) );
    gLog.answer( "*************************************************");
    gLog.answer( STR1("Current directory is:\n%1", QDir::current().path()));
    gLog.answer( "*************************************************");

    int refreshTimeout = gPanelConfig.Int("refreshTimeout");

    if( !mServerPanel->init() ) {
        gLog.error(0, "Initializing ServerPanel. Aborting...");
        gLog.flush();
        exit(EXIT_CODE_PANEL_INIT);
    }


    mSystemInfo->init( getNetworkInterface(), refreshTimeout);

    // check for registration
    //QByteArray licenseStr = gPanelConfig.String("ls").toLatin1();
    //QByteArray secret = (mMac + "3YpS^cpSxNhAMYBfnHq5#^MgeeW45&nK2qW-D7&rNz2rK@W-YhZZT7-vyvKB%GvrhQQgBFE%YFAcY2aHR&_CU95m=LREMXHY?sTn=A2XMyUN*@bWuuT!q#kY^r^z3ZL3").toLatin1();
    //QByteArray encodedSecret = QCryptographicHash::hash( secret, QCryptographicHash::Md5 ).toHex();
    mIsRegistered = true; // licenseStr == encodedSecret;


    if( !gStreamConfig.Bool("disable") ) {
        mChannelManager->init(mIsRegistered);

        if( !mServerStream->listen() )
        {
            gLog.error(0, "Stream server error listening and aboring. Is the port free?");
            gLog.flush();
            exit(EXIT_CODE_STREAMS_LISTENING);
        }


    } else {
        gLog.warning(0, QString("Channels disabled from %1").arg(STREAMS_CONFIG_NAME) );
    }


    if( !gPanelConfig.Bool("disabled") ) {
        if( !mServerPanel->listen(this) )
        {
            gLog.error(0, "Panel HTTP server error listening and aboring. Is the port free?");
            gLog.flush();
            exit(EXIT_CODE_PANEL_LISTENING);
        }
    } else {
        gLog.warning(0, QString("Panel HTTP server disabled from %1").arg(PANEL_CONFIG_NAME) );
    }

    if( gPanelConfig.Bool("showHead")) {
        gLog.showHeader(true);
    }


    gLog.cleanLogs();

#ifdef CONSOLE_READER
    connect(&gConsoleReader, SIGNAL(keyPressed(ConsoleReader::Key)), this, SLOT(keyPressed(ConsoleReader::Key)) );
    connect(&gConsoleReader, SIGNAL(textChanged()), this, SLOT(onConsoleInput()) );
#endif

    gLog.print("Loaded. Type \"help\" to see all commands...", Logger::Color::FG_CYAN);
    gLog.print("\n\n\n\r"); // TODO - this must be fixed. Try command "ls" when started
}

QString Manager::getNetworkInterface()
{
    QString ifaceName = gPanelConfig.String("interface");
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
                    mDefaultIP = ip;
                    ifaceName = iface.humanReadableName();
                    mMac = iface.hardwareAddress().toLatin1().toUpper();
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

#ifndef CONSOLE_READER
    // check for command
    QByteArray ba = mStdOut->readAll();
    if( ba.length() ) {
        char ch = ba[0];
        if( ch < 48 || ch > 122 ) {
            mStdOut->write("Invalid character.\n");
        }else {
#ifdef QT_5
            ba.remove(ba.length() - 1, 1);
#else
            ba.removeLast();
#endif
            onCommand( QString::fromUtf8( ba ) );
        }
    }
#endif

    mChannelManager->update();
    gLog.setHeader(headerJSon());
}

#ifdef CONSOLE_READER
void Manager::keyPressed(ConsoleReader::Key key)
{
    switch(key) {

        case ConsoleReader::Enter:
        {
            QString cmd = gConsoleReader.read();
            gLog.popupClean(1);
            onCommand( cmd );
        }
        break;

        case ConsoleReader::Up:
            // gLog.answer("Up");
            if( mCommandsUsedIndex < 0) {
                mCommandsUsedIndex = mCommandsUsed.length() - 1;
            }else {
                mCommandsUsedIndex --;
                if( mCommandsUsedIndex < 0 ) {
                    mCommandsUsedIndex = 0;
                }
            }

            if( mCommandsUsedIndex >= 0 ) {
                gConsoleReader.replace(mCommandsUsed[mCommandsUsedIndex]);
            }
        break;
        case ConsoleReader::Down:
            // gLog.answer("Down");
            if( mCommandsUsedIndex >= 0 ) {
                mCommandsUsedIndex ++;
                if( mCommandsUsedIndex >= mCommandsUsed.count()) {
                    mCommandsUsedIndex = mCommandsUsed.count() - 1;
                }

                if( mCommandsUsedIndex >= 0 ) {
                    gConsoleReader.replace(mCommandsUsed[mCommandsUsedIndex]);
                }
            }

        break;
        case ConsoleReader::Right:
            // gLog.answer("Right");
        break;
        case ConsoleReader::Left:
            // gLog.answer("Left");
        break;

        case ConsoleReader::Escape:
            gConsoleReader.clearLine();
        break;

        case ConsoleReader::Tab:
        {
            const QString termStr = mCommandPart.isEmpty() ? gConsoleReader.peak() : mCommandPart;

            bool isFound = false;
            for (CmdIterator it = mCommandPart.isEmpty() ? mCommands.begin() : mCommandsCurrrentIt,
                             end = mCommands.end(); it != end; ++it) {

                QString key = it.key();
                if( termStr.length() >= key.length() ) {
                    continue;
                }

                if( termStr == key.mid(0, termStr.length()) ) {

                    Cmd cmd = it.value();
                    mCommandsCurrrentIt = ++it;

                    if( mCommandsFirst.isEmpty() ) {
                        mCommandsFirst = key;
                    }

                    mCommandPart = termStr;
                    gConsoleReader.replace(key);
                    gLog.popup(cmd.mHelp, cmd.getWholeCmd(key));
                    isFound = true;
                    break;
                }
            }

            if( !isFound ) {
                if( !mCommandsFirst.isEmpty() ) {
                    CmdIterator it = mCommands.find(mCommandsFirst);
                    Cmd cmd = it.value();
                    mCommandsCurrrentIt = ++it;
                    gConsoleReader.replace(mCommandsFirst);
                    gLog.popup(cmd.mHelp, cmd.getWholeCmd(mCommandsFirst));
                }else {
                    gLog.popup("Command not found.");
                }
            }
        }
        break;


        default: break;
    }
}

void Manager::onConsoleInput()
{
    mCommandsCurrrentIt = mCommands.end();
    mCommandPart.clear();
    mCommandsFirst.clear();

    QString cmdStr = gConsoleReader.peak();

    if( mCommands.contains(cmdStr) ) {
        Cmd cmd = mCommands.find(cmdStr).value();
        QString help = cmd.mHelp;
        gLog.popup(help, cmd.getWholeCmd(cmdStr));
    }else {
        gLog.popupClean();
    }
}
#endif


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

