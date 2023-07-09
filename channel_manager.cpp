#include "channel_manager.h"
#include "process_stream.h"
#include "settings.h"
#include "logger.h"
#include "channel.h"
#include "client.h"
#include "group.h"
#include "macros.h"
#include "tools.h"
#include "os.h"
#include "parser.h"
#include "exit_codes.h"


void ChannelManager::init(bool isRegistered)
{
    mIsRegistered = isRegistered;

    QString restreamerName = gStreamConfig.String("restreamerName");

    if( restreamerName.isEmpty() ) {
        restreamerName = "ffmpeg";
    }

    Client::initStatic( gStreamConfig.Int("waitBytes") );
    Channel::initStatic();

    QString restreamerPath = STR1("./%1",restreamerName);

    if( Tools::fileExists(restreamerPath) ) {
        mRestreamerPath = restreamerPath;
    }else {
        mRestreamerPath = restreamerName;

        QStringList paths = OS::getEnvVar("PATH").split(':');

        bool isRestreamer = false;
        foreach( QString dir, paths ) {
            QString path = STR2("%1/%2", dir, restreamerName);
            if( Tools::fileExists(path) ) {
                gLog.info(1, STR1("Restreamer found in %1", path));
                isRestreamer = true;
                break;
            }
        }

        if( !isRestreamer ) {
            if( gStreamConfig.Bool("quitIfNoRestreamer")) {
                gLog.error(0, "*** Restreamer not exist in the system path! To prevent from quiting, change quitIfNoRestreamer in stream.ini.." );
                gLog.flush();
                exit(EXIT_CODE_RESTREAMER_TOOL);
            }else {
                gLog.warning(0, STR1("Specified restreamer '%1' not found!", restreamerName));
            }
        }
    }

    // Load groups
    int groupsCount = gGroupsConfig.Int("count");
    gLog.info(0, QString("Loading %1 groups from %2").arg(groupsCount).arg(gGroupsConfig.name()) );
    for( int i = 0; i < groupsCount; i ++) {
        Group* group = new Group(i);

        if( mGroups.contains( group->id() ) ){
            gLog.error(0, STR3("Group with ID=%1 already exists in %2! Skipping group from section %3", group->id(), gGroupsConfig.name(), i) );
            delete group;
            continue;
        }

        mGroups[group->id()] = group;
    }

    mIsReloadChannels = true;

    reloadChanels();
}

void ChannelManager::reloadChanels()
{
    gLog.info(0, "Reloading all channels...");

    Q_ASSERT(mIsReloadChannels);
    Q_ASSERT(!mChannels.count());

    // Load channels
    int channelsCount = gChannelsConfig.Int("count");
    gLog.info(0, STR2( "Loading %1 channels from %2", channelsCount, gChannelsConfig.name()) );
    int lastMultiplied = channelsCount + 1;
    for( int i = 0; i < channelsCount; i ++) {

        // multiply channels
        gChannelsConfig.setSection(STR(i));

        int multiply = gChannelsConfig.Int("multiply");
        if( multiply <= 0 ) multiply = 1;

        for( int j = 0; j < multiply; j ++ ) {
            Channel* ch = new Channel(this, i);

            int id = -1;
            if( !j ) {
                id = ch->id();
            } else {

                id = lastMultiplied + 10000;
                lastMultiplied ++;
            }

            if( mChannels.contains(id) ) {
                gLog.error(0, QString("Channel ID=%1 already exist in %2. Skipping chanel from section %3")
                           .arg(ch->id()).arg(CHANNELS_CONFIG_NAME).arg(i) );
                delete ch;
                continue;
            }

            // apply group
            if( ch->group() != -1 ) {
                Group* gr = mGroups.value(ch->group());
                if( gr ) {
                    gr->add(ch->id());
                } else {
                    gLog.error(0, QString("Invalid group id (%1) for channel %2").arg(ch->group()).arg(ch->id()) );
                }
            }


            mChannels[id] = ch;
            ch->overwriteId( id );
            enableChannel(id, gChannelsConfig.Bool("enabled"));
        }
    }

    mIsReloadChannels = false;
    gLog.info(0, QString("Loaded %1 channes.").arg(mChannels.count()) );

    mIsSaveAllowed = true;
}


QList<Channel *> ChannelManager::channelsFromGroup(int groupId)
{
    ChannelList list;

    if( groupId < 0 ) {
        list = Tools::mapIntPtr2listPtr<Channel>(mChannels, true);
    }else {
        // List from specified group
        Group* gr = group(groupId);

        if( gr) {
            list.reserve(gr->channelsCount());
            QList<int> channels = gr->channels();
            foreach( int channelId, channels) {
                Channel* ch = channel(channelId);
                if( ch ) list.append(ch);
            }
        }
    }

    return list;
}

QList<Group *> ChannelManager::groups()
{
    return Tools::mapIntPtr2listPtr<Group>(mGroups, false);
}

ChannelManager::ClientList ChannelManager::clients(int channelId)
{
    if( channelId < 0 ) {
        return Tools::mapIntPtr2listPtr<Client>(mClients, false);
    }
        Channel* ch = channel(channelId);
        if( ch ) {
            return ch->clients();
        }

    return ClientList();
}

Client* ChannelManager::addClient(int channelId, const QString &_ip, const QString &_agent, SocketReader* _socketReader)
{
    QMutexLocker locker(&mMutex);

    Channel* ch = channel(channelId);

    if( !ch ) {
        gLog.error(0, QString("ChannelManager::addClient(): Channel with id=%1 not found").arg(channelId) );
        return nullptr;
    }

    // if channel is not streaming
    // do not let client to connect
    if( !ch->isStreaming() ) {
        return nullptr;
    }

    gLog.info(1, QString("Adding client (%1, %2) to channel %3")
               .arg(_ip).arg(_agent).arg(channelId));

    Client* cl = new Client(channelId, _ip, _agent, _socketReader );

    DBG1("Adding client %1", (cl ? cl->id() : -1) );

    mClients[cl->id()] = cl;
    ch->addClient(cl);

    return cl;
}

void ChannelManager::removeClient(Client* cl)
{
    DBG1("Removing client %1", (cl ? cl->id() : -1) );

    Q_ASSERT(cl);
    Channel* ch = mChannels.value( cl->channelId() );
    Q_ASSERT(ch);

    cl->forceDisconnect();

    ch->removeClient(cl);
    mClients.remove(cl->id());

    delete cl;
}


bool ChannelManager::kickClient(int id)
{
    if( !mClients.contains(id) ) {
        return false;
    }

    Client* cl = mClients.value(id);
    Q_ASSERT(cl);
    cl->kick();
    return true;
}

bool ChannelManager::blockClient(int id)
{
    Client* cl = client(id);
    if( !cl) {
        return false;
    }

    QString ip = cl->ip();
    if( ip.isEmpty() ) {
        return false;
    }

    if( mBlockedIp.contains(ip) ) {
        gLog.warning(0, STR2("Client %1 (%2) already blocked!", cl->id(), ip) );
        return true;
    }

    mBlockedIp[ip] = 0;

    return true;
}


void ChannelManager::save()
{
    gChannelsConfig.clear();
    gChannelsConfig.set("count", mChannels.count());

    int i = 0;
    foreach(Channel* ch, mChannels ) {
        if( ch ) {
            ch->save(i++);
        } else {
            gLog.error(0, "*** CHANEL IS ZERO ON SAVING!!!");
        }
    }

    gChannelsConfig.resetSection();
}



#define CM_ENUM_JSON( __type__, __map__) \
QJsonArray a; foreach(__type__* m, __map__) { a.append( m->toJSon() ); } return a;

QJsonArray ChannelManager::channelsToJSon(int groupId )
{
    if( groupId >= 0 ) {
        CM_ENUM_JSON(Channel, mChannels);
    }

    QList<Channel*> channels = channelsFromGroup(groupId);
    CM_ENUM_JSON(Channel, channels);
}

QJsonArray ChannelManager::clientsToJSon()
{
    CM_ENUM_JSON(Client, mClients);
}

QJsonArray ChannelManager::groupsToJSon()
{
    CM_ENUM_JSON(Group, mGroups);
}

bool ChannelManager::importM3u(const QString &listStr, int group, bool isOverwrite, bool isCopyBk)
{
    Parser p(listStr);
    const QString header = p.firstLine();
    if( header != "#EXTM3U" ) {
        gLog.error( 0, QString("Import:Invalid m3u header %1").arg(header) );
        return false;
    }

    p.goAfter('\n');

    int id = 1;

    if( isOverwrite ) {
        gChannelsConfig.clear();
    } else {
        foreach (Channel* ch, mChannels) {
            if( ch->id() >= id ) {
                id = ch->id() + 1;
            }
        }

        gChannelsConfig.resetSection();
    }



    int count = isOverwrite ? 0 : mChannels.count();
    int countInitial = count;

    QString defaultCmd = gStreamConfig.String("restreamerDefaultCmd");

    gLog.debug(0, "Importing channels...");
    while(p.goTo("#EXTINF:", true)) {

        QString name = p.String(",", "\n");
        QString src = p.firstLine();
        QString srcBk = isCopyBk ? src : "";

        gChannelsConfig.setSection(STR(count));
        gChannelsConfig.set("id", id);
        gChannelsConfig.set("enabled", false );
        gChannelsConfig.set("name", name);
        gChannelsConfig.set("src", src );
        gChannelsConfig.set("srcBk", srcBk);
        gChannelsConfig.set("group", group);
        gChannelsConfig.set("cmd", defaultCmd);

        if( !isOverwrite) {
            Channel* ch = new Channel(this, id, name, src, srcBk, defaultCmd, group, false);
            mChannels[id] = ch;
        }

        id ++;
        count++;
    }

    gChannelsConfig.resetSection();
    gChannelsConfig.set("count", count);

    gLog.info(0, QString("Imported %1 channels.").arg(count-countInitial) );


    if( isOverwrite ) {

        gLog.debug(0, "Kicking all clients");
        // if channels are overwritten - kick all the clients
        foreach( Client* c, mClients) {
            c->kick();
        }

        gLog.debug(0, "Stopping all channels");

        mIsSaveAllowed = false;
        foreach( Channel* ch, mChannels) {
            deleteChannel(ch->id());
        }

        // and set flag to reload channels
        mIsReloadChannels = true;
    }


    return true;
}


bool ChannelManager::importM3uFile(const QString &path, int group, bool isOverwrite, bool isCopyBk)
{
    bool isOk =true;
    QString str = Tools::fileReadAllUtf8(path, &isOk);
    if( !isOk)
        return false;

    return importM3u(str, group, isOverwrite, isCopyBk);
}

QString ChannelManager::exportM3u(int groupId, bool isRealId, bool isOutput )
{
    QString result;
    QTextStream ts(&result);

    QString ip = gStreamConfig.String("ipM3u");
    QString port = gStreamConfig.String("port");
    QString path = STR2("http://%1:%2/", ip, port );

    ts << "#EXTM3U";

    ChannelList list = channelsFromGroup(groupId);
    foreach( Channel* ch, list ) {
        ts << "\n#EXTINF:";

        ts << (isRealId ? ch->id() : -1) << "," << ch->name() << "\n";

        if( isOutput ) {
           ts << path << ch->id();
        } else
        {
           ts << ch->source();
        }

    }


    return result;
}

QStringList ChannelManager::exportOutputs(int groupId)
{
    QStringList outputs;
    QString ip = gStreamConfig.String("ipM3u");
    QString port = gStreamConfig.String("port");
    QString path = STR2("http://%1:%2", ip, port );

    ChannelList list = channelsFromGroup(groupId);
    foreach( Channel* ch, list ) {
        outputs.append( STR2("%1/%2", path, ch->id()) );
    }

    return outputs;
}

bool ChannelManager::exportOutputsFile(const QString &path, int groupId)
{
    QFile f(path);
    if( !f.open(QIODevice::WriteOnly)) {
        gLog.error(0, STR1("Cannot export channels into file \"%1\"", path));
        return false;
    }

    QStringList list = exportOutputs(groupId);
    bool isFirstRow = true;
    foreach( QString row, list) {
        if( isFirstRow ) {
            isFirstRow = false;
        } else {
            f.write("\n");
        }

        f.write(row.toUtf8());
    }

    gLog.info(0, STR2("Export %1 channels into file \"%2\"", list.count(), path));
    return true;
}

bool ChannelManager::deleteChannel(int id)
{
    Channel* ch = channel(id);
    if( !ch) {
        return false;
    }

    // first disable it
    enableChannel(id, false);

    ChannelReq* req = new ChannelReq;
    req->id = id;
    req->action = Action::Delete;
    manipulateChannelsRequest(false, req);

    return true;
}

int ChannelManager::newChannel(QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled)
{
    int id = 1;
    QList<int> list = mChannels.keys();
    foreach( int currentId, list) {
        if( id <= currentId ) {
            id = currentId + 1;
        }
    }

    ChannelReq* req = new ChannelReq;
    req->action = Action::New;
    req->id = id;
    req->name = _name;
    req->source = _source;
    req->sourceBack = _sourceBack;
    req->cmd = _cmd;
    req->group = _group;
    req->isEnabled = _isEnabled;

    manipulateChannelsRequest(false, req);

    return id;
}

void ChannelManager::setChannel(int id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group)
{
    ChannelReq* req = new ChannelReq;
    req->action = Action::Set;
    req->id = id;
    req->name = _name;
    req->source = _source;
    req->sourceBack = _sourceBack;
    req->cmd = _cmd;
    req->group = _group;

    manipulateChannelsRequest(false, req);
}

void ChannelManager::enableChannel(int id, bool is)
{
    ChannelReq* req = new ChannelReq;
    req->action = is ? Action::Enable : Action::Disable;
    req->id = id;
    manipulateChannelsRequest(false, req);
}

void ChannelManager::enableChannels(int groupId, bool is)
{
    ChannelReq* req = new ChannelReq;
    req->action = is ? Action::EnableAll : Action::DisableAll;
    req->id = groupId;
    manipulateChannelsRequest(false, req);
}

void gEnableChannel(Channel* ch, bool is)
{
    ch->setEnabled(is);
}

void ChannelManager::disableChannelInternal(Channel* ch)
{
    Q_ASSERT(ch);

    ClientList list = clients(ch->id());
    foreach( Client* cl, list) {
        cl->kick();
    }

    gEnableChannel(ch, false);

}

bool ChannelManager::saveGroups()
{
    gGroupsConfig.clear();

    gGroupsConfig.set("count", mGroups.count());

    int index = 0;
    foreach( Group* gr, mGroups) {
        gGroupsConfig.setSection(STR(index++));
        gGroupsConfig.set("id", gr->id());
        gGroupsConfig.set("name", gr->name());
    }

    return true;
}

void ChannelManager::update()
{
    foreach( Client* cl, mClients) {
        Q_ASSERT(cl);
        if( !cl->isKick() ) {
            continue;
        }

        removeClient(cl);
    }

    if( mIsReloadChannels && !mClients.count() && mChannels.isEmpty() ) {
        // clear channels requests
        foreach( ChannelReq* chReq, mChannelsRequest) {
            delete chReq;
        }
        mChannelsRequest.clear();

        // it's time to reload channels
        reloadChanels();
    } else {
        manipulateChannelsRequest(true);
    }
}


int ChannelManager::calculateStartDelay(const Channel* fromChannel)
{
    int delayStart = gStreamConfig.Int("delayStart");
    int allDelay = 0;

    foreach(Channel* ch, mChannels) {

        if( fromChannel == ch ) {
            continue;
        }

        if( ch->isAboutToStart() || ch->isStarting() )
            allDelay += delayStart;
    }

    return allDelay;
}

Group* ChannelManager::newGroup(const QString &name)
{
    int id = 1;
    foreach( Group* gr, mGroups) {
        if( gr->id() >= id ) {
            id = gr->id() + 1;
        }
    }

    Group* gr = new Group(id, name);
    mGroups[id] = gr;
    saveGroups();
    return gr;
}

bool ChannelManager::deleteGroup(int id)
{
    Group* gr = group(id);
    if( !gr) {
        return false;
    }

    mGroups.remove(id);
    saveGroups();
    return true;
}

bool ChannelManager::setGroup(int id, const QString &name)
{
    Group* gr = group(id);
    if( !gr) {
        return false;
    }

    gr->setName(name);
    saveGroups();
    return true;
}

void ChannelManager::manipulateChannelsRequest(bool isClear, ChannelReq *req)
{
    QMutexLocker locker(&mMutex);

    if( !mIsRegistered ) {
        return;
    }

    if( isClear ) {
        bool isSave = false;

        foreach(ChannelReq* chReq, mChannelsRequest){
            bool isDeleteRequest = true;
            isSave = true;

            Channel* ch = nullptr;

            if(  chReq->action < Action::New ) {
                ch = channel(chReq->id);
                Q_ASSERT(ch);
            }

            switch( chReq->action ) {

                case Action::Enable:
                    gEnableChannel( ch, true );
                break;

                case Action::Disable: {
                    disableChannelInternal(ch);
                    break;
                }

                case Action::New: {
                    ch = new Channel(this, chReq->id, chReq->name, chReq->source, chReq->sourceBack, chReq->cmd, chReq->group, chReq->isEnabled);
                    mChannels[chReq->id] = ch;
                }
                break;

                case Action::Set:
                    ch = channel(chReq->id);
                    ch->set(chReq->name, chReq->source, chReq->sourceBack, chReq->cmd, chReq->group);
                break;

                case Action::Delete:
                    if( !ch->hasAliveProcess() ) {
                        gLog.warning(0, STR1("Channel %1 DELETED", ch->id()) );
                        mChannels.remove(ch->id());
                        delete ch;
                    } else {
                        isDeleteRequest = false;
                        isSave = false;
                    }

                break;

                case Action::EnableAll: {
                    ChannelList list = channelsFromGroup(chReq->id);
                    foreach( Channel* ch, list) {
                        if( ch->isEnabled() ) continue;
                        gEnableChannel(ch, true);
                    }
                }
                break;
                case Action::DisableAll: {
                    ChannelList list = channelsFromGroup(chReq->id);
                    foreach( Channel* ch, list) {
                        if( !ch->isEnabled() ) continue;
                        disableChannelInternal(ch);
                    }
                }
                break;
            } // switch

            if( isDeleteRequest ) {
                mChannelsRequest.removeOne(chReq);
                delete chReq;
            }
        } // foreach

        if( isSave && mIsSaveAllowed ) {
            save();
        }
    } // end isClear
    else {
        mChannelsRequest.append(req);
    }
}

ChannelManager::~ChannelManager()
{
    foreach(Group* gr, mGroups) {
        delete gr;
    }
    mGroups.clear();

/// TODO
// Do not delete client, couse when they are disconnecting
// they are deleted already
//    foreach(Client* cl, mClients) {
//        delete cl;
//    }
    mClients.clear();

    foreach(Channel* ch, mChannels) {
        delete ch;
    }
    mChannels.clear();
}

