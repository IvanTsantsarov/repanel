#include <QAbstractSocket>
#include <QTextStream>

#include "tools.h"



Tools gTools;

Tools::Tools(QObject *parent) : QObject(parent)
{
}



#define TOOLS_SOCKET_OPTION(__socket__, __opt__) << #__opt__ << "=" << __socket__->socketOption(QAbstractSocket::__opt__).toString() << "\n"
QString Tools::printSocketOptions(QAbstractSocket *s)
{
    QString result;
    QTextStream ts(&result);

    // QAbstractSocket::SendBufferSizeSocketOption;
    ts
    TOOLS_SOCKET_OPTION(s, LowDelayOption)
    TOOLS_SOCKET_OPTION(s, KeepAliveOption)
    TOOLS_SOCKET_OPTION(s, MulticastTtlOption)
    TOOLS_SOCKET_OPTION(s, MulticastLoopbackOption)
    TOOLS_SOCKET_OPTION(s, TypeOfServiceOption)
    TOOLS_SOCKET_OPTION(s, SendBufferSizeSocketOption)
    TOOLS_SOCKET_OPTION(s, ReceiveBufferSizeSocketOption)
    TOOLS_SOCKET_OPTION(s, PathMtuSocketOption);

    return result;
}

int Tools::str2int(const QString &str)
{
    return atoi(str.toUtf8().data());
}

float Tools::str2float(const QString &str)
{
    return static_cast<float>( atof(str.toUtf8().data()) );
}

double Tools::str2double(const QString &str)
{
    return atof(str.toUtf8().data());
}
