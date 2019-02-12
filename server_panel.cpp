#include "pussy.h"
#include "server_panel.h"
#include "logger.h"
#include "settings.h"
#include "httpserver/httplistener.h"

ServerPanel::ServerPanel(QObject* parent)
    : QObject(parent)
{
}

void ServerPanel::listen()
{
    new HttpListener(gPanelConfig.settings(), new RequestHandlerPanel(parent()));
}

RequestHandlerPanel::RequestHandlerPanel(QObject *parent) :
    HttpRequestHandler (parent)
{
}

#include <QFileInfo>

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
