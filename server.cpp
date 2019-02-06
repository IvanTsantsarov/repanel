#include "server.h"
#include "logger.h"
#include "settings.h"

#include <QTcpServer>
#include <QHttpMultiPart>

Server::Server()
{
    mServer = new QTcpServer(this);

}

void Server::listen()
{

}
