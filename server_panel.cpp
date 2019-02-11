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
 /*
    response.setStatus(200, "OK");
    // send some pages
    response.write("<html><body>");
    response.write(gPussy.get());
    response.write("</body></html>",true);
    */
/*
    QString path = request.getPath();

    QFile file(QString(":/res/site/%1").arg(path));
    file.open(QIODevice::ReadOnly);
    response.write(file.readAll());

    response.setHeader("Content-type", "text/html; charset=utf-8");
    response.setStatus(200, "OK");
*/

    response.setHeader("Content-Type", "text/html; charset=ISO-8859-1");

    if (request.getParameter("action")=="show")
    {
        response.write("<html><body>");
        response.write("Name = ");
        response.write(request.getParameter("name"));
        response.write("<br>City = ");
        response.write(request.getParameter("city"));
        response.write("</body></html>",true);
    }
    else
    {
        response.write("<html><body>");
        response.write("<form method=\"post\">");
        response.write("  <input type=\"hidden\" name=\"action\" value=\"show\">");
        response.write("  Name: <input type=\"text\" name=\"name\"><br>");
        response.write("  City: <input type=\"text\" name=\"city\"><br>");
        response.write("  <input type=\"submit\">");
        response.write("</form>");
        response.write("</body></html>",true);
    }

}
