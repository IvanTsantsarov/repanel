#include "server_stream.h"
#include "logger.h"
#include "settings.h"
#include "httpserver/httplistener.h"

ServerStream::ServerStream(QObject *parent)
    : QObject(parent)
{
}

void ServerStream::listen()
{
    new HttpListener(gStreamsConfig.settings(), new RequestHandlerStream(parent()));
}

RequestHandlerStream::RequestHandlerStream(QObject *parent) :
    HttpRequestHandler (parent)
{
}

void RequestHandlerStream::service(HttpRequest &request, HttpResponse &response)
{
    response.setStatus(200, "");

    response.write("Connection: keep-alive\n"
                   "Pragma: no-cache\n"
                   "Content-Type: application/octet-stream\n"
                   "Accept-Ranges: bytes\n"
                   "Date: Fri, 08 Feb 2019 19:03:42 GMT\n");

    // ready to send


}
