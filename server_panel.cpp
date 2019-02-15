#include <QFileInfo>
#include <QJsonDocument>

#include "pussy.h"
#include "server_panel.h"
#include "logger.h"

#include "manager.h"
#include "channel.h"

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
    if( path == "/") {
        path = "/index.html";
    }

    QFile file(QString("../repanel/res/site%1").arg(path));

    if( !file.exists() ) {
        gLog.error(0, QString("Site:File from panel site not exists: %1").arg(path));
    }

    if( !file.open(QIODevice::ReadOnly) ) {
        gLog.error(0, QString("Site:Error opening file from panel site: %1").arg(path));
    }


    QString requestType = request.getParameter("request");
    if( !requestType.isEmpty() ) {
        if( !serviceRequest(requestType, request, response) ) {
            response.setStatus(200, "OK");
            return;
        }
    } else
    {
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
            gLog.warning(0, QString("Site:Not supported file extensio for Content-type:").arg(ext) );
            response.setStatus(415, "File format not supported");
        }

        response.setHeader("Content-Type", contentType.toUtf8());

        QByteArray ba = file.readAll();
        ba.append("\r\n");
        response.write(ba);
    }

    response.setStatus(200, "OK");
}

bool RequestHandlerPanel::serviceRequest(const QString& requestType,
                                         HttpRequest &request,
                                         HttpResponse &response)
{
    response.setHeader("Content-Type", "application/json");

    if( requestType == "channels") {
        respChannels(response, request.getParameter("groupId").toInt());
    } else {
        return false;
    }

    return true;
}



void RequestHandlerPanel::respChannels(HttpResponse &response, int groupId)
{
    QList<Channel*> list = mManager->cm()->channelsFromGroup(groupId);

    QJsonArray jarr;
    foreach( Channel* ch, list) {
        jarr.append(ch->toJSon());
    }

    QJsonObject all;
    all["header"] = mManager->headerJSon();
    all["channels"] = jarr;

    QJsonDocument jdoc(all);
    response.write( jdoc.toJson() );
}
