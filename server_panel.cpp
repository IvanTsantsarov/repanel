#include <QFileInfo>
#include <QJsonDocument>

#include "pussy.h"
#include "server_panel.h"
#include "logger.h"

#include "manager.h"
#include "channel.h"
#include "channel_manager.h"

#include "settings.h"
#include "httpserver/httplistener.h"

ServerPanel::ServerPanel(QObject* parent)
    : QObject(parent)
{
}

void ServerPanel::listen(Manager* manager)
{
    new HttpListener(gPanelConfig.settings(), new RequestHandlerPanel(manager, parent()));
}

RequestHandlerPanel::RequestHandlerPanel(Manager *manager, QObject *parent) :
    HttpRequestHandler(parent),
    mManager(manager)
{
}


void RequestHandlerPanel::service(HttpRequest &request, HttpResponse &response)
{
    QString path = request.getPath().trimmed();

    bool isCmd = !request.getParameter("cmd").isEmpty();
    bool isPath = path.length() > 1;

    if( !isCmd || isPath ){

        if( path == "/") {
            path = "/index.html";
        }

        if( !respFile(path, response)){
            return;
        }
    }


    if(  isCmd ) {
        serviceRequest(request, response);
    }
}

bool RequestHandlerPanel::respFile(const QString &path, HttpResponse &response)
{
    QFile file(QString("../repanel/res/site%1").arg(path));

    if( !file.exists() ) {
        gLog.error(0, QString("Site:File from panel site not exists: %1").arg(path));

        response.setStatus(200, "OK"); // todo error not found

        return false;
    }

    if( !file.open(QIODevice::ReadOnly) ) {
        gLog.error(0, QString("Site:Error opening file from panel site: %1").arg(path));
        return false;
    }

    QFileInfo fi(file);
    const QString ext = fi.suffix();
    QString contentType;

    if( !ext.compare("html", Qt::CaseInsensitive) ) {
        contentType = "text/html";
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

    QByteArray ba = file.readAll();
    ba.append("\r\n");
    response.write(ba);

    response.setStatus(200, "OK");

    return true;
}

bool RequestHandlerPanel::serviceRequest(HttpRequest &request,
                                         HttpResponse &response)
{
    const QString cmd = QString::fromUtf8(request.getParameter("cmd"));
    int i0 = request.getParameter("p0").toInt();

    if( respChannels(cmd, response, i0 )) {
        return true;
    } else if( respChannelsBtn(cmd, i0)) {
        response.setStatus(204, "Button executed");
        return true;
    }

    return false;
}



bool RequestHandlerPanel::respChannels(const QString& cmd, HttpResponse &response, int groupId)
{
    QList<Channel*> list = mManager->cm()->channelsFromGroup(groupId);

    UnitId::JsonMode mode;

    if( cmd == "chR") {
        mode = UnitId::JsonMode::Refresh;
    }else if( cmd == "chP") {
        mode =  UnitId::JsonMode::Page;
    }else if( cmd == "chS") {
        mode = UnitId::JsonMode::Set;                
    }else {
        return false;
    }

    QJsonArray jarr;
    foreach( Channel* ch, list) {
        jarr.append(ch->toJSon(mode));
    }

    response.setStatus(200, "OK");
    response.setHeader("Content-Type", "application/json");

    QJsonObject all;
    all["header"] = mManager->headerJSon();
    all["channels"] = jarr;

    QJsonDocument jdoc(all);
    response.write( jdoc.toJson() );

    return true;
}

bool RequestHandlerPanel::respChannelsBtn(const QString &cmd, int channelId)
{

    // 204 No Content

    if( cmd == "chOn") {
        mManager->channelEnable(channelId, true);
    }else if( cmd == "chOff") {
        mManager->channelEnable(channelId, false);
    }else if( cmd == "chDel") {
        mManager->channelDelete(channelId);
    }else {
        return false;
    }

    return true;
}
