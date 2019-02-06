#include "server.h"
#include "logger.h"
#include "settings.h"
#include "pussy.h"

#include "httpserver/httplistener.h"


Server::Server(QObject* parent)
{

}

void Server::listen()
{
    new HttpListener(gConf.settings(), new RequestHandler(parent()));
}


RequestHandler::RequestHandler(QObject *parent) :
    HttpRequestHandler (parent)
{

}

void RequestHandler::service(HttpRequest &request, HttpResponse &response)
{
    // everythink happnes here
    response.write("<html><body>");
    response.write(gPussy.get());
    response.write("</body></html>",true);
}
