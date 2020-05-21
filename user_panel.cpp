#include <QUrl>
#include <QDir>
#include <QSettings>

#include "version.h"
#include "settings.h"
#include "group.h"
#include "client.h"
#include "tools.h"
#include "user_panel.h"
#include "manager.h"
#include "logger.h"
#include "channel.h"
#include "channel_manager.h"
#include "server_panel.h"
#include "macros.h"
#include "os.h"



#define USER_CONFIG_DIR ".config/" NAME_LOW
#define USER_PANEL_FILE "users"
#define USER_PANEL_PATH "~/" USER_CONFIG_DIR "/" USER_PANEL_FILE

#define USER_PANELL_ENTRY_MIN_LEN 3
#define USER_PANELL_ENTRY_MAX_LEN 20



////////////////////////////////////////////////////////////////////////////////////////////////
/// UserPanel Static
////////////////////////////////////////////////////////////////////////////////////////////////

bool UserPanel::mDisableLogin = false;
QString UserPanel::mAccountsFilePath;
QMap<QByteArray, QByteArray> UserPanel::mAccounts;
QString UserPanel::mErrorStrings[static_cast<int>(UserPanel::Error::ErrorLast)];

int UserPanel::userInit()
{
    QDir dir(QDir::home());
    if( !dir.exists(USER_CONFIG_DIR) ) {
        if( !dir.mkdir(USER_CONFIG_DIR) ) {
            gLog.error(0, STR2( "Cannot create directory \"%1\" for storing clients list \"%2\"",
                                USER_CONFIG_DIR,  USER_PANEL_FILE) );
        }
    }

    QSettings s(PANEL_CONFIG_NAME, QSettings::IniFormat);
    mDisableLogin = s.value("disableLogin").toBool();

    mErrorStrings[INT(Error::Ok)] = "Ok";
    mErrorStrings[INT(Error::Exists)] = "User already exists";
    mErrorStrings[INT(Error::NotFound)] = "User not found";
    mErrorStrings[INT(Error::LoginPass)] = "Invalid password";
    mErrorStrings[INT(Error::LoginPassOld)] = "Invalid old password";
    mErrorStrings[INT(Error::EntryShort)] = "Entry too short";
    mErrorStrings[INT(Error::EntryLong)] = "Entry too long";
    mErrorStrings[INT(Error::EntrySimple)] = "Entry too simple";
    mErrorStrings[INT(Error::EntrySymbol)] = "Entry wrong symbol";
    mErrorStrings[INT(Error::EntryNoChar)] = "Entry symbol not a number or a character";
    mErrorStrings[INT(Error::NoAdmin)] = "Anly admin can do this";
    mErrorStrings[INT(Error::AdminDel)] = "You cannot delete admin";

    mAccounts.clear();

    mAccountsFilePath = gPanelConfig.Bool("centralLogin") ? USER_PANEL_PATH : USER_PANEL_FILE;
    return Tools::loadBaMap(mAccounts, mAccountsFilePath);
}


UserPanel::Error UserPanel::userCheckLoginEntry(const QByteArray &str, int& index)
{
    foreach(char ch, str) {

        if( !isprint(ch)) {
            return Error::EntrySymbol;
        }

        if(!isalnum(ch)) {
            return Error::EntryNoChar;
        }

        index ++;
    }

    if( index < USER_PANELL_ENTRY_MIN_LEN ) {
        return Error::EntryShort;
    }

    if( index > USER_PANELL_ENTRY_MAX_LEN ) {
        return Error::EntryLong;
    }

    return Error::Ok;
}


bool UserPanel::userAdd(const QByteArray &name, const QByteArray &passHash, QString* errStr)
{
    int index = 0;
    Error err = userCheckLoginEntry(name, index);
    if( !userOk(err) ) {
        if( errStr ) {
            *errStr = userErrorString(err);
        }
        gLog.error( 0, STR2("userAdd: Name: %1 @%2", userErrorString(err), index) );
        return false;
    }

    if( mAccounts.contains(name)) {

        if( errStr ) {
            *errStr = userErrorString(Error::Exists);
        }

        gLog.error( 0, STR1("userAdd: %1", userErrorString(Error::Exists)) );
        return false;
    }

    mAccounts[name] = passHash;

    return Tools::saveBaMap(mAccounts, mAccountsFilePath);
}


bool UserPanel::userDel(const QByteArray &name, QByteArray* passHash, QString* errStr)
{
    if( !mAccounts.contains(name)) {
        if( errStr ) {
            *errStr = userErrorString(Error::NotFound);
        }
        gLog.error(0, userErrorString(Error::NotFound));
        return false;
    }

    if( passHash ) {

        if( mAccounts.value(name) != *passHash) {
            if( errStr ) {
                *errStr = userErrorString(Error::LoginPass);
            }
            gLog.error(0, userErrorString(Error::LoginPass));
            return false;
        }
    }

    mAccounts.remove(name);

    return Tools::saveBaMap(mAccounts, mAccountsFilePath);
}

bool UserPanel::userChangePass(const QByteArray &name, const QByteArray &passHashNew, QByteArray *passHash, QString *errStr)
{
    if( !mAccounts.contains(name)) {
        if( errStr ) {
            *errStr = userErrorString(Error::NotFound);
        }
        gLog.error(0, userErrorString(Error::NotFound));
        return false;
    }

    if( passHash ) {
        if( mAccounts.value(name) != *passHash) {
            if( errStr ) {
                *errStr = userErrorString(Error::LoginPassOld);
            }
            gLog.error(0, userErrorString(Error::LoginPassOld));
            return false;
        }
    }

    mAccounts[name] = passHashNew;

    return Tools::saveBaMap(mAccounts, mAccountsFilePath);
}

bool UserPanel::userExists(const QByteArray &name)
{
    return mAccounts.contains(name);
}

bool UserPanel::userLogin(const QByteArray &name, const QByteArray &passHash, QString* errorMsg)
{
    QString errStr;
    Error err = Error::Ok;

    if( !userExists(name)) {
        err = Error::NotFound;
    }else if( mAccounts.value(name) != passHash) {
        err = Error::LoginPass;
    }

    if( Error::Ok == err) {
        return true;
    }

    errStr = userErrorString(err);
    gLog.error(1, STR2("userLogin: User \"%1\" %2", QString::fromUtf8(name), errStr) );
    if( errorMsg ) {
        *errorMsg = errStr;
    }
    return false;
}

QString UserPanel::userErrorString(UserPanel::Error err)
{
    return mErrorStrings[INT(err)];
}

QString UserPanel::userInfo()
{
    QByteArray all;
    QList<QByteArray> names = mAccounts.keys();
    foreach( QByteArray name, names ) {
        all.append(name);
        all.append('\n');
    }

    return QString::fromUtf8(all);
}

QJsonObject UserPanel::toJson()
{
    QJsonObject json = UserHttp::toJson();
    json["name"] = QString::fromUtf8(mLoginName);
    return json;
}


////////////////////////////////////////////////////////////////////////////////////////////////
/// UserPanel
////////////////////////////////////////////////////////////////////////////////////////////////

UserPanel::UserPanel(ServerPanel *_server, const SessionHttp &_session) :
    UserHttp (_session),
    mLoginTime(true, false),
    mServer(_server)
{
}

QString UserPanel::info()
{
    QString infoStr;
    if( mIsLoggedIn) {
        infoStr.append( STR1("Name:%1\n", QString::fromUtf8(mLoginName)) );
        infoStr.append( STR1("Uptime:%1\n", mLoginTime.string()) );
    }else {
        infoStr.append("Not Logged.\n");
    }
    infoStr.append( UserHttp::info() );
    return infoStr;
}


bool UserPanel::onRequest( RequestHttp &request, ResponseHttp &response )
{
    QString path = request.getPath();
    QByteArray login_page = "/login.html";
    QByteArray index_page = "/index.html";


    const QByteArray cmd = request.getParameter("cmd");
    bool isCmd = !cmd.isEmpty();
    bool isPath = path.length() > 1;

    if( !mustLogin() ) {
        if( !isCmd || isPath ) {
            if( path == "/") {
                path = index_page;
            }

            if( !respFile(path, request, response)){
                return true;
            }
        }

        if( isCmd ) {
            if( cmd == "logout" ) {
                mIsLoggedIn = false;
                return false;
            }
            respAll(request, response);
        }

        return true;
    }

    ////////// Login

     if( !isCmd ) {
        if( path == "/") {
            path = login_page;
        } else {
            QFileInfo fi(path);
            const QString ext = fi.suffix().toLower();

            if( (ext == "html") && (login_page != path) )
                path = login_page;
        }

        if( !respFile(path, request, response)){
            if( !respFile(login_page, request, response)){
                return false;
            }
        }
    } else
    {
         if( cmd != "login") {
             response.redirect("/");
             return false;
         }

         QByteArray name = request.getParameter("user");
         QByteArray passHash = request.getParameter("pass");

         QString errMsg;
         if( !UserPanel::userLogin(name, passHash, &errMsg) )
         {
             response.setParam("error");
             response.setParam("msg", errMsg);
             response.redirect(login_page);
             mIsLoggedIn = false;
             mLoginTime.paused();
             return true;
         } else {
             // Logged in successful
             mIsLoggedIn = true;
             mLoginName = name;
             mLoginTime.reset();
             respFile(index_page, request, response);
             response.setStatus(200, "OK");
         }


     }

     return true;
}


bool UserPanel::respFile(const QString &path, RequestHttp &request, ResponseHttp &response )
{
    if( !request.getParameter("chExp").isEmpty() ) {
        int id = request.getParameter("chExp").toInt();
        response.setHeader("Content-Disposition", "attachment; filename=channels.m3u" );
        response.setHeader("Content-Type", "application/force-download");
        response.setHeader("Content-Transfer-Encoding", "binary");
        response.setHeader("Accept-Ranges", "bytes" );
        response.setHeader("Cache-Control", "public");
        response.setHeader("Pragma", "public");
        response.write( mServer->manager()->cm()->exportM3u(id).toUtf8() );
        response.setStatus(200, "OK");
        return true;
    }

    return mServer->site()->responseFile(path, response);
}

bool UserPanel::respAll(RequestHttp &request, ResponseHttp &response)
{
    response.setStatus(200, "OK");

    const QString cmd = QString::fromUtf8(request.getParameter("cmd"));
    int i0 = request.getParameter("p0").toInt();
    int ch = request.getParameter("ch").toInt();
    QString prefix = cmd.left(2);

    if( respHeader( cmd, response)) {
        return true;
    } else   if( respChannels(prefix, cmd, request, response, i0 )) {
        return true;
    } else if( respChannelsBtn(prefix, cmd, i0)) {
        return true;
    } else if( respLog(prefix, cmd, response, i0, ch )) {
        return true;
    } else if( respClients(prefix, cmd, response, i0)) {
        return true;
    } else if( respGroup(prefix, cmd, request, response, i0)) {
        return true;
    } else if( respUsers(prefix, cmd, request, response)) {
        return true;
    } else if( respTools(prefix, cmd, request, response)) {
        return true;
    } else if( respConfig(prefix, cmd, request, response)) {
        return true;
    } else if( respFooter(cmd, response)) {
        return true;
    }

    return false;
}


bool UserPanel::respChannels(const QString &prefix, const QString& cmd, RequestHttp& request, ResponseHttp &response, int id)
{
    if( prefix != "ch") {
        return false;
    }

    UnitId::JsonMode mode;

    bool isSave = false;

    if( cmd == "chR") {
        mode = UnitId::JsonMode::Refresh;
    }else if( cmd == "chP") {
        mode = UnitId::JsonMode::Page;
    }else if( cmd == "chG") { // get channels info
        mode = UnitId::JsonMode::Set;
    }else if( cmd == "chGr") { // get available groups
        mode = UnitId::JsonMode::Set;
    }else if( cmd == "chS") {
        mode = UnitId::JsonMode::Set;
        isSave = true;
    }else if( cmd == "chExp") {
        // not working now - export is from files
        response.writeData( mServer->manager()->cm()->exportM3u(id).toUtf8() );
        response.setStatus(200, "OK");
        return true;
    }else if( cmd == "chImp") {
        // request.getUploadedFile()
        return true;
    }else {
        return false;
    }

    QJsonObject all;


    if(UnitId::JsonMode::Set == mode) {
        // Single channel

        Channel* ch = nullptr;
        if( id >= 0 ){
            ch = mServer->manager()->cm()->channel(id);
            all["valid"] = ch ? 1 : 0;
        }

        if( isSave ) {
            // channel set/new (save)
            // TODO! Here parameters MUST not be percentage encoded, but
            // the browser encoded them twice !! Fix must be applied in java script
            QString name = request.getParameter("name");
            QString src = request.getParameter("src");
            QString srcBk = request.getParameter("srcBk");
            QString cmd = request.getParameter("args");
            int group = request.getParameter("gr").toInt();

            if( id >= 0 ) {
                Q_ASSERT(ch);

                if( ch->group() != group ) {
                    Group* oldGroup = cm()->group(ch->group());
                    Group* newGroup = cm()->group(group);
                    if( oldGroup ) {
                        oldGroup->remove(ch->id());
                    }

                    if( newGroup ) {
                        newGroup->add(ch->id());
                    }
                }

                cm()->setChannel(id, name,  src, srcBk, cmd, group);
            } else {
                cm()->newChannel(name, src, srcBk, cmd, group, false );
            }

            all["confirm"] = 1;
            all["string"] = QString("Channel %1 (%2) saved!").arg(name).arg(id);

        } else {
            // channel get

            if( cmd == "chG" ) {
                all["channel"] = ch ? ch->toJSon(mode) : Channel::emptyJson();
            }

            ChannelManager::GroupList list = mServer->manager()->cm()->groups();

            QJsonArray jarr;
            foreach( Group* gr, list) {
                jarr.append(gr->toJSon(mode));
            }

            all["groups"] = jarr;
        }

    } else {
        // multiple channels
        QList<Channel*> list = mServer->manager()->cm()->channelsFromGroup(id);

        QJsonArray jarr;
        foreach( Channel* ch, list) {
            jarr.append(ch->toJSon(mode));
        }

        all["channels"] = jarr;
        all["grId"] = id;

        Group* gr = mServer->manager()->cm()->group(id);
        QString grName = STR2( "%1 (%2)", (gr ? gr->name() : "<All groups>"), jarr.count() );
        all["grName"] = grName;
    }

    if( !isSave ) {
        all["header"] = mServer->manager()->headerJSon();
    }

    response.writeJson(all);
    response.setStatus(200, "OK");

    return true;
}

bool UserPanel::respGroup(const QString &prefix, const QString &cmd, RequestHttp &request, ResponseHttp &response, int id)
{
    if( prefix != "gr") {
        return false;
    }

    QJsonObject all;

    if( cmd == "grS" ) {

        Group* gr;
        if( id < 0 ) {
            gr = cm()->newGroup( request.getParameter("name") );
        } else {
            gr = cm()->group(id);
            if( !gr ) {
                return true;
            }

            cm()->setGroup( gr->id(), request.getParameter("name") );
        }

        all["confirm"] = 1;
        all["string"] = QString("Group %1 (%2) saved!").arg(gr->name()).arg(id);

    } else if( cmd == "grDel" ) {
        cm()->deleteGroup(id);
        return true;
    } else if( cmd == "grG" ) {
        Group* gr = cm()->group(id);
        if( gr ) {
            QJsonObject json;
            json["name"] = gr->name();
            json["id"] = gr->id();
            all["group"] = json;
        }
    } else if( cmd == "grP" ) {
        QJsonArray jarr;

        // multiple channels
        QList<Group*> list = cm()->groups();

        foreach( Group* gr, list) {
            jarr.append(gr->toJSon(UnitId::JsonMode::Page));
        }

        all["groups"] = jarr;

    } else {
        return false;
    }

    all["header"] = mServer->manager()->headerJSon();

    response.writeJson(all);
    response.setStatus(200, "OK");

    return true;
}

bool UserPanel::respChannelsBtn(const QString &prefix, const QString &cmd, int id)
{
    if( prefix != "ch") {
        return false;
    }

    if( cmd == "chOn") {
//        gLog.debug(0, "======== PLAY ==========");
        cm()->enableChannel(id, true);
    }else if( cmd == "chOff") {
//        gLog.debug(0, "======== STOP ==========");
        cm()->enableChannel(id, false);
    }else if( cmd == "chOnAll") {
        gLog.debug(0, "======== PLAY ALL ==========");
        cm()->enableChannels(id, true);
    }else if( cmd == "chOffAll") {
        gLog.debug(0, "======== STOP ALL ==========");
        cm()->enableChannels(id, false);
    }else if( cmd == "chDel") {
        cm()->deleteChannel(id);
    }else {
        return false;
    }


    return true;
}

bool UserPanel::respHeader(const QString &cmd, ResponseHttp &response)
{
    if( "getH" != cmd ) {
        return false;
    }

    QJsonObject json;
    json["header"] = m()->headerJSon();
    response.writeJson( json );
    response.setStatus(200, "OK");

    return true;
}

bool UserPanel::respFooter(const QString &cmd, ResponseHttp &response)
{
    if( cmd == "getF" ) {
        QJsonObject json;
        json["version"] = QString(VERSION) + (!mServer->manager()->isRegistered() ? ".." : "");
        json["user"] = QString::fromUtf8(mLoginName);
        json["mac"] = mServer->manager()->getMac();
        response.writeJson(json);
        return true;
    }

    return false;
}

bool UserPanel::respClients(const QString &prefix, const QString &cmd, ResponseHttp &response, int id)
{
    if( prefix != "cl") {
        return false;
    }

    if( "clDel" == cmd ) {

        bool result = cm()->kickClient(id);
        if( result ) {

        } else {

        }

        return true;
    } else if( "clP" == cmd || "clR" == cmd) {
        QJsonObject all;

        ChannelManager::ClientList list = cm()->clients(id);

        QJsonArray jarr;

        foreach( Client* cl, list) {

            QString channelName;

            Channel* ch = cm()->channel(cl->channelId());
            if( ch ) {
                channelName = ch->name();
            } else {
                channelName = "<invalid ch>";
            }

            jarr.append(cl->toJSon(true, channelName));
        }

        all["clients"] = jarr;
        all["header"] = m()->headerJSon();

        response.writeJson( all);
        response.setStatus(200, "OK");

        return true;
    }

    return false;
}

bool UserPanel::respUsers(const QString &prefix, const QString &cmd, RequestHttp &request, ResponseHttp &response)
{
    if( prefix != "us") {
        return false;
    }

    QByteArray users_page = "/manage-users.html";

    if( "usP" == cmd  || "usR" == cmd ) {
        QJsonObject all;
        QJsonArray jarr;

        if( "usP" == cmd  ) {
            QList<QByteArray> names = mAccounts.keys();
            foreach( QByteArray name, names) {
                QJsonObject json;
                json["name"] = QString::fromUtf8(name);
                jarr.append(json);
            }
            all["users"] = jarr;
        };

        all["header"] = m()->headerJSon();

        response.writeJson( all);
        response.setStatus(200, "OK");

        return true;
    }

    QString errStr;
    QByteArray name;
    bool isAdmin = "admin" == mLoginName;
    QByteArray passHash = request.getParameter("pass");

    if( isAdmin ) {
        // change all other users params
        name = request.getParameter("name");
    }else {
        // change only self parameters (normal user)
        name = mLoginName;

        if( "usPass" == cmd ) {
            QByteArray passHashNew = request.getParameter("passNew");

            if( !userChangePass(name, passHashNew, &passHash, &errStr)) {
                response.setParam("error");
                response.setParam("msg", errStr);
                response.redirect(users_page);
            } else {
                mServer->removeUser(name);
                mIsLoggedIn = false;
                response.redirect("/login.html");
                return true;
            }
            return true;
        } else {
            response.setParam("error");
            response.setParam("msg", userErrorString(Error::NoAdmin) );
            response.redirect(users_page);
            return true;
        }
    }


    // Only admin proceedes

    if( "usAdd" == cmd ) {
        if( !userAdd(name, passHash, &errStr)) {
            response.setParam("error");
            response.setParam("msg", errStr);
            response.redirect(users_page);
        }else {
            response.setParam("done");
            response.setParam("msg", STR1( "User \"%1\" added", QString::fromUtf8(name)) );
            response.redirect(users_page);
        }
        return true;
    } else if( "usDel" == cmd ) {
        if( "admin" == name ) {
            response.setParam("error");
            response.setParam("msg", userErrorString(Error::AdminDel) );
            response.redirect(users_page);
        } else if( !userDel(name, nullptr, &errStr)) {
            response.setParam("error");
            response.setParam("msg", errStr);
            response.redirect(users_page);
        } else {
            response.setParam("error");
            response.setParam("msg", STR1( "User \"%1\" removed", QString::fromUtf8(name))  );
            response.redirect(users_page);
        }
        return true;
    } else if( "usPass" == cmd ) {
        QByteArray passHashNew = request.getParameter("passNew");
        bool isChangeAdmin = name == "admin";
        if( !userChangePass(name, passHashNew, isChangeAdmin ? &passHash : nullptr, &errStr)) {
            response.setParam("error");
            response.setParam("msg", errStr);
            response.redirect(users_page);
        }else {
            if( isChangeAdmin ) {
                mServer->removeUser("admin");
                mIsLoggedIn = false;
            }
            response.setParam("done");
            response.setParam("msg", STR1( "Password of user \"%1\" changed.", QString::fromUtf8(name)) );
            response.redirect(users_page);
        }
        return true;
    }

    return false;
}

bool UserPanel::respTools(const QString &prefix, const QString &cmd, RequestHttp &request, ResponseHttp& response)
{
    if( prefix != "ts") {
        return false;
    }

    if( cmd == "tsRestartApp") {
        gOS.restartApp();
        return true;
    } else if( cmd == "tsConfig") {
        return true;
    } else if( cmd == "tsRestart") {
        gLog.debug(0, "Restart remotely.");
        gOS.runShellCmd("bash repanel.sh restart", 300);
        response.redirect("/login.html");
        return true;
    } else if( cmd == "tsUpdate") {
        gLog.debug(0, "Update remotely.");
        gOS.runShellCmd("bash update.sh start", 300);
        response.redirect("/login.html");
        return true;
    } else if( cmd == "tsBackup") {
        gLog.debug(0, "Backup remotely.");
        gOS.runShellCmd("bash backup.sh start", 300);
        response.redirect("/index.html");
        return true;
    } else if( cmd == "tsRestore") {
        gLog.debug(0, "Restore remotely.");
        gOS.runShellCmd("bash backup.sh restore", 300);
        response.redirect("/login.html");
        return true;
    } else if( cmd == "tsImport") {
        QByteArray listTxt = request.getParameter("list");
        int group = request.getParameter("gr").toInt();
        bool isOverwrite = request.getParameter("ov").toInt();
        bool isCopyBk = request.getParameter("bk").toInt();
        cm()->importM3u(listTxt, group , isOverwrite, isCopyBk );
        return true;
    }

    return false;
}

bool UserPanel::respConfig(const QString &prefix, const QString &cmd, RequestHttp &request, ResponseHttp &response)
{
    if( prefix != "cf") {
        return false;
    }

    Settings* s = nullptr;
    bool isSet = false;

    if( cmd == "cfPanelG" || cmd == "cfPanelS") {
        isSet = cmd == "cfPanelS";
        s = &gPanelConfig;
    } else if( cmd == "cfStreamG" || cmd == "cfStreamS") {
        isSet = cmd == "cfStreamS";
        s = &gStreamConfig;
    } else {
        gLog.error(0, STR1("Unknown config request %1", cmd));
        return true;
    }


    if( isSet ) {
        // set given params into config file
        ListBA params = request.paramsNames();
        MapBA paramsMap = request.paramsMap();

        foreach( const QByteArray& paramName, params) {
            if( paramName == "cmd") {
                continue;
            }

            s->set( paramName, QString::fromUtf8(paramsMap.value(paramName)) );
        }

    } else {
        // return given params

        QJsonObject json;

        ListBA params = request.paramsNames();
        foreach( const QByteArray& paramName, params) {
            if( paramName == "cmd") {
                continue;
            }

            json[paramName] = s->String(paramName);
        }

        QJsonObject all;

        all["config"] = json;
        all["header"] = mServer->manager()->headerJSon();
        response.writeJson(all);
        response.setStatus(200, "OK");
    }

    return true;
}

bool UserPanel::respLog(const QString &prefix, const QString &cmd, ResponseHttp &response, int verbose, int channel)
{
    if( prefix != "lg") {
        return false;
    }

    QJsonArray arr;

    if( cmd == "lgR") {
        QJsonObject json;
        json["header"] = mServer->manager()->headerJSon();
        QJsonArray entries = gLog.getJson(mLogTick, verbose, channel);
        json["log"] = entries;
        response.writeJson(json);
        return true;
    }

    return false;
}

Manager *UserPanel::m()
{
    return mServer->manager();
}

ChannelManager *UserPanel::cm()
{
    return mServer->manager()->cm();
}
