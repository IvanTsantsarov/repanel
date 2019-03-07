#ifndef USER_PANEL_H
#define USER_PANEL_H

#include "server_http.h"

class SitePanel;
class Manager;
class ServerPanel;
class ChannelManager;

class UserPanel : public UserHttp
{

    static QByteArray userAccountRow(const QByteArray& name, const QByteArray &passHash);
public:
    enum struct Error
    {
        Ok = 0,
        Exists,
        NotFound,
        LoginPass,
        EntryShort,
        EntryLong,
        EntrySimple,
        EntrySymbol,
        EntryNoChar,
        ErrorLast
    };

private:
    static QMap<QByteArray, QByteArray> mAccounts;
    static QString mErrorStrings[static_cast<int>(Error::ErrorLast)];

    static Error userCheckLoginEntry(const QByteArray& str, int &index);

public:
    static bool userOk(Error err){ return Error::Ok == err; }
    static int userInit();
    static bool userAdd(const QByteArray& name, const QByteArray& passHash);
    static bool userDel(const QByteArray& name);
    static bool userExists(const QByteArray& name);
    static bool userLogin(const QByteArray& name, const QByteArray& passHash);

    static QString userErrorString(Error err);

    static bool userCommand(const QString& cmd, const QString& strArg1, const QString& strArg2 = QString() );

private:
    void onRequest( RequestHttp &request, ResponseHttp &response );

    bool respAll( RequestHttp& request, ResponseHttp& response );
    bool respFile(const QString &path, RequestHttp &request, ResponseHttp &response);
    bool respChannels(const QString &cmd, RequestHttp &request, ResponseHttp &response, int id);
    bool respChannelsBtn(const QString &cmd, int channelId);
    bool respHeader(const QString &cmd, ResponseHttp &response );
    bool respClients(const QString& cmd,  ResponseHttp &response, int id );

    ServerPanel* mServer = nullptr;
    Manager* m();
    ChannelManager* cm();

public:
    UserPanel( ServerPanel* _server );
};


#endif // USER_PANEL_H
