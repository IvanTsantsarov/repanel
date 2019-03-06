#include <QFileInfo>
#include <QJsonDocument>
#include <QUrl>
#include <QDir>

#include "pussy.h"
#include "compress.h"
#include "server_panel.h"
#include "logger.h"

#include "manager.h"
#include "group.h"
#include "channel.h"
#include "client.h"
#include "channel_manager.h"

#include "macros.h"
#include "tools.h"
#include "settings.h"


#define SITE_DIR "../repanel/res/site/"

////////////////////////////////////////////////////////////////////////////////////////////////
/// ServerPanel
////////////////////////////////////////////////////////////////////////////////////////////////


ServerPanel::ServerPanel(QObject* parent)
    : ServerHttp (parent)
{
    mSite = new SitePanel( SITE_DIR );
}

ServerPanel::~ServerPanel()
{
    delete mSite;
    mSite = nullptr;
}

bool ServerPanel::init()
{
    QDir dir(SITE_DIR);
    if( dir.exists()) {
        return mSite->init(false);
    } else {
        return mSite->init(true);
    }
}

void ServerPanel::listen(Manager* _manager)
{
    mManager = _manager;
    ServerHttp::listen( &gPanelConfig );
}

UserHttp *ServerPanel::createNewUser()
{
    return new User(this);
}


////////////////////////////////////////////////////////////////////////////////////////////////
/// User
////////////////////////////////////////////////////////////////////////////////////////////////

User::User(ServerPanel *_server) :
    mServer(_server)
{
}


void User::onRequest( RequestHttp &request, ResponseHttp &response )
{
    QString path = request.getPath();

    bool isCmd = !request.getParameter("cmd").isEmpty();
    bool isPath = path.length() > 1;

    if( !isCmd || isPath ) {

        if( path == "/") {
            path = "index.html";
        }

        if( !respFile(path, request, response)){
            return;
        }
    }


    if( isCmd ) {
        respAll(request, response);
    }
}


bool User::respFile(const QString &path, RequestHttp &request, ResponseHttp &response )
{
    QString endPath = path.mid(1);//QString(SITE_PATH "%1").arg(path);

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

    return mServer->site()->responseFile(path, response);;
}

bool User::respAll(RequestHttp &request, ResponseHttp &response)
{
    response.setStatus(200, "OK");

    const QString cmd = QString::fromUtf8(request.getParameter("cmd"));
    int i0 = request.getParameter("p0").toInt();

    if( respHeader( cmd, response)) {
        return true;
    } else   if( respChannels(cmd, request, response, i0 )) {
        return true;
    } else if( respChannelsBtn(cmd, i0)) {
        return true;
    } else if( respClients(cmd, response, i0)) {
        return true;
    }

    return false;
}



bool User::respChannels(const QString& cmd, RequestHttp& request, ResponseHttp &response, int id)
{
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
            QString name = QUrl::fromPercentEncoding( request.getParameter("name") );
            QString src = QUrl::fromPercentEncoding( request.getParameter("src") );
            QString srcBk = QUrl::fromPercentEncoding( request.getParameter("srcBk") );
            QString cmd = QUrl::fromPercentEncoding( request.getParameter("args") );
            int group = request.getParameter("gr").toInt();

            if( id >= 0 ) {
                mServer->manager()->cm()->setChannel(id, name,  src, srcBk, cmd, group);
            } else {
                mServer->manager()->cm()->newChannel(name, src, srcBk, cmd, group, false );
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

bool User::respChannelsBtn(const QString &cmd, int id)
{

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

bool User::respHeader(const QString &cmd, ResponseHttp &response)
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

bool User::respClients(const QString &cmd, ResponseHttp &response, int id)
{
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
            // jarr.append(cl->toJSon("clR" == cmd));
            jarr.append(cl->toJSon(false));
        }

        all["clients"] = jarr;
        all["header"] = m()->headerJSon();

        response.writeJson( all);
        response.setStatus(200, "OK");

        return true;
    }

    return false;
}

Manager *User::m()
{
    return mServer->manager();
}

ChannelManager *User::cm()
{
    return mServer->manager()->cm();
}

////////////////////////////////////////////////////////////////////////////////////////////////
/// SitePanel
////////////////////////////////////////////////////////////////////////////////////////////////


SitePanel::SitePanel(const QString &dir) :
    SiteHttp(dir)
{
    mCompress = new Compress;
}

SitePanel::~SitePanel()
{
    delete mCompress;
    mCompress = nullptr;
}

bool SitePanel::init(bool useCompressed)
{
    mIsUseCompessed = useCompressed;

#ifdef QT_DEBUG
    // make compression of the site
    gLog.info( 1, STR1("Infalting \"%1\"", siteDir()) );
    if( mCompress->inflateInFile( siteDir(), "../repanel/res/site.comp", true) ){
        gLog.info( 1, "Inflated in \"../repanel/res/site.comp\"");
        gLog.info( 1, "Now you must build again to include compressed site into the resources" );
    } else {
        gLog.warning( 0, "Error inflating - maybe directory is missing. Will use site from the resources...");
        // read compressed files from resources
        if( !mCompress->deflate(":/res/site.comp") ) {
            gLog.error( 0, "*** Error deflating \":/res/site.comp\"!" );
            return false;
        }
    }
#else
    // read compressed files from resources
    if( !mCompress->deflate(":/res/site.comp") ) {
        gLog.error( 0, "*** Error deflating \":/res/site.comp\"!" );
        return false;
    }
#endif
    if( mIsUseCompessed ) {
        gLog.info(0, "* Using compressed site: :/res/site.comp/" );
    } else {
        gLog.info(0, STR1("* Using site from directory: %1", siteDir()) );
    }



    return true;
}

QByteArray SitePanel::readFile(const QString &path, bool *isOk)
{
    if( mIsUseCompessed ) {
        return mCompress->file(path, isOk);
    }

    return SiteHttp::readFile(path, isOk);
}
