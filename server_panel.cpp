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


#define SITE_PATH "../repanel/res/site"

ServerPanel::ServerPanel(QObject* parent)
    : ServerHttp (parent)
{
}

void ServerPanel::listen(Manager* manager)
{
    ServerHttp::listen( &gPanelConfig, new ConnectionPanel(manager, parent()) );
}

ConnectionPanel::ConnectionPanel(Manager *manager, QObject *) :
    mManager(manager)
{

#ifdef QT_DEBUG
    QString dirName = gSite.inflateDir();
    QDir dir(dirName);
    mIsLoadFromDir = !dirName.isEmpty() && dir.exists();
#endif
}


void ConnectionPanel::onRequest( RequestHttp &request, ResponseHttp &response)
{
    QString path = request.getPath();

    bool isCmd = !request.getParameter("cmd").isEmpty();
    bool isPath = path.length() > 1;

    if( !isCmd || isPath ) {

        if( path == "/") {
            path = "/index.html";
        }

        if( !respFile(path, request, response)){
            return;
        }
    }


    if( isCmd ) {
        serviceRequest(request, response);
    }
}

bool ConnectionPanel::includeFile(QByteArray& text, const QString& srcPath , int &level)
{
    int index = text.indexOf("<?");

    if( level > 4 ) {
        gLog.debug(1, QString("ERROR:Include nesting level %1 > 4 in %2").arg(level).arg(srcPath) );
        return false;
    }

    level++;

    while( index >= 0) {
        int start = index + 2;
        int end = text.indexOf("?>", start);

        if( end < 0) {
            gLog.debug(1, QString("ERROR:Include missing ?> ending sequence in %1").arg(srcPath) );
            return false;
        }
        int len = end - start;
        QByteArray name = text.mid(start, len);

        if( name.length() > 100 ) {
            gLog.debug(1, QString("ERROR:Included file name too long in %1").arg(srcPath));
            return false;
        }

        QString path = QString::fromUtf8(name);//QString(SITE_PATH "/%1").arg(QString::fromUtf8(name));
        QByteArray content = gSite.file(path, mIsLoadFromDir);
        if( !content.isEmpty() ) {
            includeFile(content, path, level);
            text.replace(start - 2, len + 4, content);
        }else {
            gLog.debug(1, QString("ERROR:Opening included file: %1 in %2").arg(path).arg(srcPath));
        }

        index = text.indexOf("<?", start + len);
    }

    return true;
}

void ConnectionPanel::respWriteJson(ResponseHttp &response, const QJsonObject &json)
{
    QByteArray ba = Tools::json2utf8(json);
    response.setHeader("Content-Type", "application/json; charset=utf-8");
    response.setHeader("Content-Length", ba.size());
    response.write(ba);
}

void ConnectionPanel::respWriteData(ResponseHttp &response, const QByteArray &data)
{
    response.setHeader("Content-Type", "application/octet-stream");
    response.setHeader("Content-Length", data.size());
    response.write(data);
}

bool ConnectionPanel::respFile(const QString &path, RequestHttp &request, ResponseHttp &response )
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
        response.write( mManager->cm()->exportM3u(id).toUtf8() );
        response.setStatus(200, "OK");
        return true;
    }

    QByteArray fileContent = gSite.file(endPath, mIsLoadFromDir);
    if( fileContent.isEmpty() ) {
        gLog.error(0, QString("Site:File from panel site not exists: %1").arg(path));
        response.setStatus(404, QString("%1").arg(path).toUtf8() ); // todo error not found
        return false;
    }


    QString ext;

    int suffixIndex = endPath.lastIndexOf('.');
    if( suffixIndex >= 0 ) {
        ext = endPath.mid(suffixIndex + 1);
    }

    QString contentType;
    bool checkInclude = false;

    if( !ext.compare("html", Qt::CaseInsensitive) ) {
        contentType = "text/html";
        checkInclude = true;
    } else if( !ext.compare("js", Qt::CaseInsensitive) ) {
        contentType = "application/javascript";
    } else if( !ext.compare("css", Qt::CaseInsensitive) ) {
        contentType = "text/css";
    } else if( !ext.compare("jpg", Qt::CaseInsensitive) ||
               ext.compare("jpeg", Qt::CaseInsensitive) ) {
        contentType = "image/jpg";
    } else if( !ext.compare("png", Qt::CaseInsensitive)) {
        contentType = "image/png";
    } else if( !ext.compare("ico", Qt::CaseInsensitive)) {
        contentType = "image/ico";
    } else {
        gLog.warning(0, QString("Site:Not supported file extension for Content-type:").arg(ext) );
        response.setStatus(415, "File format not supported");
    }

    response.setHeader("Content-Type", contentType.toUtf8());


    if( checkInclude ) {
        int level = 0;
        includeFile(fileContent, path, level);
    }

    fileContent.append("\r\n");
    response.write(fileContent);

    response.setStatus(200, "OK");

    return true;
}

bool ConnectionPanel::serviceRequest(RequestHttp &request,
                                         ResponseHttp &response)
{
    response.setStatus(200, "OK");

    // here crashes HTTP serverafter kick, because it's not a place to set content-type
    // but without this
    // response.setHeader("Content-Type", "application/json; charset=utf-8");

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



bool ConnectionPanel::respChannels(const QString& cmd, RequestHttp& request, ResponseHttp &response, int id)
{

    UnitId::JsonMode mode;

    bool isSave = false;


    if( cmd == "chR") {
        mode = UnitId::JsonMode::Refresh;
    }else if( cmd == "chP") {
        mode =  UnitId::JsonMode::Page;
    }else if( cmd == "chG") { // get channels info
        mode = UnitId::JsonMode::Set;
    }else if( cmd == "chGr") { // get available groups
        mode = UnitId::JsonMode::Set;
    }else if( cmd == "chS") {
        mode = UnitId::JsonMode::Set;
        isSave = true;
    }else if( cmd == "chExp") {
        // not working now - export is from files
        respWriteData( response, mManager->cm()->exportM3u(id).toUtf8() );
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
            ch = mManager->cm()->channel(id);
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
                mManager->cm()->setChannel(id, name,  src, srcBk, cmd, group);
            } else {
                mManager->cm()->newChannel(name, src, srcBk, cmd, group, false );
            }

            all["confirm"] = 1;
            all["string"] = QString("Channel %1 (%2) saved!").arg(name).arg(id);

        } else {
            // channel get

            if( cmd == "chG" ) {
                all["channel"] = ch ? ch->toJSon(mode) : Channel::emptyJson();
            }

            ChannelManager::GroupList list = mManager->cm()->groups();

            QJsonArray jarr;
            foreach( Group* gr, list) {
                jarr.append(gr->toJSon(mode));
            }

            all["groups"] = jarr;
        }


    } else {
        // multiple channels
        QList<Channel*> list = mManager->cm()->channelsFromGroup(id);

        QJsonArray jarr;
        foreach( Channel* ch, list) {
            jarr.append(ch->toJSon(mode));
        }

        all["channels"] = jarr;
        all["grId"] = id;

        Group* gr = mManager->cm()->group(id);
        QString grName = STR2( "%1 (%2)", (gr ? gr->name() : "<All groups>"), jarr.count() );
        all["grName"] = grName;
    }

    if( !isSave ) {
        all["header"] = mManager->headerJSon();
    }

    respWriteJson(response, all);
    response.setStatus(200, "OK");

    return true;
}

bool ConnectionPanel::respChannelsBtn(const QString &cmd, int id)
{

    if( cmd == "chOn") {
//        gLog.debug(0, "======== PLAY ==========");
        mManager->channelEnable(id, true);
    }else if( cmd == "chOff") {
//        gLog.debug(0, "======== STOP ==========");
        mManager->channelEnable(id, false);
    }else if( cmd == "chOnAll") {
        gLog.debug(0, "======== PLAY ALL ==========");
        mManager->channelsEnable(id, false);
    }else if( cmd == "chOffAll") {
        gLog.debug(0, "======== STOP ALL ==========");
        mManager->channelsEnable(id, false);
    }else if( cmd == "chDel") {
        mManager->channelDelete(id);
    }else {
        return false;
    }


    return true;
}

bool ConnectionPanel::respHeader(const QString &cmd, ResponseHttp &response)
{
    if( "getH" != cmd ) {
        return false;
    }

    QJsonObject json;
    json["header"] = mManager->headerJSon();
    respWriteJson(response, json );
    response.setStatus(200, "OK");

    return true;
}

bool ConnectionPanel::respClients(const QString &cmd, ResponseHttp &response, int id)
{
    if( "clDel" == cmd ) {

        bool result = mManager->cm()->kickClient(id);
        if( result ) {

        } else {

        }

        return true;
    } else if( "clP" == cmd || "clR" == cmd) {
        QJsonObject all;

        ChannelManager::ClientList list = mManager->cm()->clients(id);

        QJsonArray jarr;
        foreach( Client* cl, list) {
            // jarr.append(cl->toJSon("clR" == cmd));
            jarr.append(cl->toJSon(false));
        }

        all["clients"] = jarr;
        all["header"] = mManager->headerJSon();

        respWriteJson(response, all);
        response.setStatus(200, "OK");

        return true;
    }

    return false;
}

/*
QString ConnectionPanel::decodeParam(RequestHttp &request, const QByteArray &name)
{
    QByteArray param = request.getParameter(name);
    return QUrl::fromPercentEncoding(param);
}
*/
