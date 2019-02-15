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

    response.setStatus(200, "OK");

    QFile file(QString("../repanel/res/site%1").arg(path));

    if( !file.exists() ) {
        gLog.error(0, QString("Site:File from panel site not exists: %1").arg(path));
    }

    if( !file.open(QIODevice::ReadOnly) ) {
        gLog.error(0, QString("Site:Error opening file from panel site: %1").arg(path));
    }

    // request.getParameter()



    if( checkRequestService(request, response) ) {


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
}

bool RequestHandlerPanel::checkRequestService(HttpRequest &request, HttpResponse &response)
{
    return false;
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
