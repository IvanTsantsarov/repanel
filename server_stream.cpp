#include "server_stream.h"
#include "logger.h"
#include "settings.h"
#include "channel.h"
#include "httpserver/httplistener.h"

ServerStream::ServerStream(ChannelManager *manager, QObject *parent)
    : QObject(parent), mChannelManager(manager)
{
}

void ServerStream::listen()
{
    new HttpListener(gStreamsConfig.settings(), new RequestHandlerStream(mChannelManager, this));
}

RequestHandlerStream::RequestHandlerStream(ChannelManager* manager, QObject *parent) :
    HttpRequestHandler (parent),
    mChannelManager(manager)
{
}

void RequestHandlerStream::service(HttpRequest &request, HttpResponse &response)
{
    /// TODO: Debug it!
    if( request.getMethod() == "GET") {

        response.setStream(true);

        response.setHeader("Connection:", "keep-alive");
        response.setHeader("Pragma:", "no-cache");
        response.setHeader("Content-Type", "application/octet-stream");
        response.setHeader("Accept-Ranges:", "bytes");
        response.setHeader("Transfer-Encoding", "chunked" );

        int channelId = request.getPath().replace("/", "").toInt();

        QTcpSocket* socket = response.getSocket();

        if( !mChannelManager->channel(channelId)->clientsCount() ) {
            mChannelManager->addClient( channelId,
                                        socket->peerAddress().toString(),
                                        request.getHeader("User-Agent"),
                                        socket);
        }
    }
}
