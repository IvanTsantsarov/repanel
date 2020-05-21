#ifndef USER_PANEL_H
#define USER_PANEL_H

#include "server_http.h"
#include "uptime.h"


class SitePanel;
class Manager;
class ServerPanel;
class ChannelManager;

class UserPanel : public UserHttp
{

public:
    enum struct Error
    {
        Ok = 0,
        Exists,
        NotFound,
        LoginPass,
        LoginPassOld,
        EntryShort,
        EntryLong,
        EntrySimple,
        EntrySymbol,
        EntryNoChar,
        NoAdmin,
        AdminDel,
        ErrorLast
    };

private:
    bool mIsLoggedIn = false;
    QByteArray mLoginName;
    UpTime mLoginTime;
    int mLogTick = -1;

    static bool mDisableLogin;
    static QString mAccountsFilePath;
    static QMap<QByteArray, QByteArray> mAccounts;
    static QString mErrorStrings[static_cast<int>(Error::ErrorLast)];
    static Error userCheckLoginEntry(const QByteArray& str, int &index);

public:
    static bool userOk(Error err){ return Error::Ok == err; }
    static int userInit();
    static bool userAdd(const QByteArray& name, const QByteArray& passHash, QString *errStr = nullptr);
    static bool userDel(const QByteArray& name, QByteArray *passHash = nullptr, QString *errStr = nullptr);
    static bool userChangePass(const QByteArray& name, const QByteArray& passHashNew, QByteArray *passHash = nullptr, QString *errStr = nullptr);

    static bool userExists(const QByteArray& name);
    static bool userLogin(const QByteArray& name, const QByteArray& passHash, QString *errorMsg = nullptr);

    static QString userErrorString(Error err);
    static QString userInfo();

    bool isLoggedIn(){ return mIsLoggedIn; }
    bool mustLogin(){ return !mIsLoggedIn && !mDisableLogin; }
    QByteArray name(){ return mLoginName; }

    QJsonObject toJson();

private:
    bool onRequest( RequestHttp &request, ResponseHttp &response );

    bool respAll( RequestHttp& request, ResponseHttp& response );
    bool respFile(const QString &path, RequestHttp &request, ResponseHttp &response);
    bool respChannels(const QString& prefix, const QString &cmd, RequestHttp &request, ResponseHttp &response, int id);
    bool respGroup(const QString& prefix, const QString &cmd, RequestHttp &request, ResponseHttp &response, int id);
    bool respChannelsBtn(const QString& prefix, const QString &cmd, int channelId);
    bool respHeader(const QString &cmd, ResponseHttp &response );
    bool respFooter(const QString &cmd, ResponseHttp &response );

    bool respClients(const QString& prefix, const QString& cmd,  ResponseHttp &response, int id );
    bool respUsers(const QString& prefix, const QString& cmd, RequestHttp &request,  ResponseHttp &response);
    bool respTools(const QString& prefix, const QString& cmd, RequestHttp &request, ResponseHttp &response);
    bool respConfig(const QString& prefix, const QString& cmd, RequestHttp &request, ResponseHttp &response);
    bool respLog(const QString& prefix, const QString& cmd, ResponseHttp &response, int verbose, int channel);


    ServerPanel* mServer = nullptr;
    Manager* m();
    ChannelManager* cm();

public:
    UserPanel( ServerPanel* _server, const SessionHttp& _session );
    QString info();
};


#endif // USER_PANEL_H
