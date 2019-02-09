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

void RequestHandlerPanel::service(HttpRequest &request, HttpResponse &response)
{
    response.setStatus(200, "OK");
    // send some pages
    response.write("<html><body>");
    response.write(gPussy.get());
    response.write("</body></html>",true);
}
