
#include "tools.h"
#include "logger.h"
#include "macros.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"
#include "client.h"


//////////////////////////////////////////////////////////////////////
/// InitId
//////////////////////////////////////////////////////////////////////

int UnitId::gGlobalId = 10;

UnitId::UnitId(int _id, QString _name, Settings *_settings) :
    mId(_id),
    mName(_name),
    mSettings(_settings)
{
    Q_ASSERT(_settings);
}

UnitId::UnitId(int _section, Settings *_settings)
{
    Q_ASSERT(_settings);

    mSettings = _settings;
    mSettings->setSection(QSTR(_section));

    mId = mSettings->Int("id");
    mName = mSettings->String("name");

    // get greatest id if loading from INI file
    if( gGlobalId < mId )
        gGlobalId = mId;
}

void UnitId::save(int _section)
{
    mSettings->setSection(QSTR(_section));
    mSettings->set("id", mId );
    mSettings->set("name", mName);
}

void UnitId::fromJson(QJsonObject &json)
{
    mName = json["name"].toString();
    mId = json["id"].toInt();

    if( mId < 0 ) {
        // if mId < 0 - generate some
        mId = ++ gGlobalId;
    }
}

QJsonObject UnitId::toJSon(JsonMode mode)
{
    QJsonObject json;

    json["id"] = mId;

    if( mode != JsonMode::Refresh ) {
        json["name"] = mName;
    }

    return json;
}

QString UnitId::info()
{
    return Tools::json2str(toJSon(JsonMode::Info), false);
}


//////////////////////////////////////////////////////////////////////
/// Channel
//////////////////////////////////////////////////////////////////////

void Channel::createStreams(int delay)
{
    if( !mSource.isEmpty() ) {
        mStream = new ProcessStream( makeStreamCommand(), this, delay );
        connect( mStream, SIGNAL(onStreamNotStarting()), this, SLOT(onPrimaryNotStarting()) );
        connect( mStream, SIGNAL(onStreamStart()), this, SLOT(onPrimaryStart()) );
        connect( mStream, SIGNAL(onStreamStop()), this, SLOT(onPrimaryStop()) );
    } else {
        gLog.warning(0, QString("Channel %1 missing source.").arg(mId) );
    }

    if( !mSourceBack.isEmpty() ) {
        mStreamBk = new ProcessStream( makeStreamCommand(true), this, -1 );
        connect( mStreamBk, SIGNAL(onStreamNotStarting()), this, SLOT(onSecondaryNotStarting()) );
        connect( mStreamBk, SIGNAL(onStreamStart()), this, SLOT(onSecondaryStart()) );
        connect( mStreamBk, SIGNAL(onStreamStop()), this, SLOT(onSecondaryStop()) );
    }else {
        gLog.warning(0, QString("Channel %1 missing back source.").arg(mId) );
    }
}

QString Channel::makeStreamCommand(bool isBackStream)
{
    QString cmd = mCmd;
    cmd.replace( "{src}", isBackStream ? mSourceBack : mSource);
    return QString("ffmpeg %1").arg(cmd);
}

Channel::Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled) :
    UnitId( _id, _name, &gChannelsConfig )
{
    mSource = _source;
    mSourceBack = _sourceBack;
    mCmd = _cmd;
    mGroup = _group;
    mIsEnabled = _isEnabled;

    int delay =  mIsEnabled ? 0 : -1;
    createStreams(delay);

    // save channels if created with this constructor
    int section = gChannelsConfig.Int("count");
    save(section);
    gChannelsConfig.set("count", section + 1);

    gLog.info(0, QString(" * New channel with id=%1 added and saved as last sections in %2").arg(_id).arg(CHANNELS_CONFIG_NAME) );
}

Channel::Channel(int _section, int _delay) :
    UnitId(_section, &gChannelsConfig)
{
    mIsEnabled = gChannelsConfig.Bool("enabled");

    mCmd = mSettings->String("cmd");
    mGroup = mSettings->Int("group");
    mSource = mSettings->String("src");
    mSourceBack = mSettings->String("srcBk");

    int delay =  mIsEnabled ? _delay : -1;
    createStreams(delay);
}


Channel::~Channel()
{
    if( mStream ) {
        disconnect( mStream, SIGNAL(onStreamNotStarting()), this, SLOT(onPrimaryNotStarting()) );
        disconnect( mStream, SIGNAL(onStreamStart()), this, SLOT(onPrimaryStart()) );
        disconnect( mStream, SIGNAL(onStreamStop()), this, SLOT(onPrimaryStop()) );
        delete mStream;
        mStream = nullptr;
    }

    if( mStreamBk ) {
        disconnect( mStreamBk, SIGNAL(onStreamNotStarting()), this, SLOT(onSecondaryNotStarting()) );
        disconnect( mStreamBk, SIGNAL(onStreamStart()), this, SLOT(onSecondaryStart()) );
        disconnect( mStreamBk, SIGNAL(onStreamStop()), this, SLOT(onSecondaryStop()) );
        delete mStreamBk;
        mStream = nullptr;
    };
}

void Channel::save(int _section)
{
    UnitId::save(_section);
    mSettings->set("cmd", mCmd);
    mSettings->set("group", mGroup);
    mSettings->set("src", mSource);
    mSettings->set("srcBk", mSourceBack);
}

Client* Channel::addClient(Client *c)
{
    Q_ASSERT(c);
    mClients.append(c);
    return c;
}

void Channel::removeClient(Client *c)
{
    Q_ASSERT(c);
    mClients.removeOne(c);
}

void Channel::sendStream(const QByteArray &data)
{
    foreach(Client* c, mClients) {
        c->sendStream(data);
    }
}

void Channel::fromJSon(QJsonObject& json)
{
    UnitId::fromJson(json);

    mSource = json["src"].toString();
    mSourceBack = json["src_bk"].toString();
    mCmd = json["cmd"].toString();
    mGroup = json["group"].toInt();

    bool isOn = json["on"].toBool();

    if( mStream ) {
        if( isOn && !mStream->isAlive() ) {
            mStream->start();
        } else if( !isOn && mStream->isAlive()){
            mStream->terminate(true);
        }
    }
}

QJsonObject Channel::toJSon(JsonMode mode)
{
    QJsonObject json = UnitId::toJSon(mode);

    switch(mode) {
    case JsonMode::Info:
    case JsonMode::Set: // On Settings Page (request param = chS)
        // send all info
        json["cmd"] = mCmd;
        json["src"] = mSource;
        json["srcBk"] = mSourceBack;
        if( mode != JsonMode::Info ) {
            break;
        }

    [[clang::fallthrough]];
    case JsonMode::Page: // On loading Page (request param = chP)
        if( mGroup >= 0) {
            json["gr"] = mGroup;
        }else {
            json["gr"] = "<none>";
        }

        json["txt"] = mStream->inputInfo();

    [[clang::fallthrough]];
    case JsonMode::Refresh:
        // On realtime (refresh) (request param = chR)

        json["st"] = static_cast<int>(mStatus); // static_cast<int>(4 * Tools::rnd(0, 1));
//        json["br"] = mStream->outputBitrate(); // bitrate
//        json["bru"] = mStream->outputBitrateSuffix(); // // bitrate unit
        json["br"] = QString( "%1%2").arg(mStream->outputBitrate(), 0, 'f', 1).arg(mStream->outputBitrateSuffix());

        json["cpu"] = mCpuPerc;
        json["mem"] = mMemPerc;
        json["ut"] = mStream->uptime();

        break;
    }

    return json;
}

void Channel::setEnabled(bool is)
{
    if( !mStream ) {
        return;
    }

    if( mStream->isAlive() == is ) {
        return;
    }

    if( is ) {
        mStream->start();
    } else {
        mStream->terminate(true);
    }
}

bool Channel::isOn()
{
    return (mStream && mStream->isAlive()) ||
           (mStreamBk && mStreamBk->isAlive());
}

void Channel::update()
{

}
//////////////////////////////////////////////////////////////////////////////////////////////////
///
///

void Channel::onPrimaryNotStarting()
{
    gLog.error(0, QString("Primary source %1 for channel %2 not starting.").arg(mSource).arg(mId) );

    mStatus = Status::StartingBk;

    if( mStreamBk ) {
        mStreamBk->start();
    }
}

void Channel::onPrimaryStop()
{
    mStatus = Status::StartingBk;

    gLog.error(0, QString("Primary source %1 for channel %2 stopped.").arg(mSource).arg(mId) );

    if( mStreamBk ) {
        mStreamBk->start();
    }
}

void Channel::onPrimaryStart()
{
    gLog.info(1, QString("Started source %1 for channel %2...").arg(mSource).arg(mId) );

    if( mStreamBk && !mStream->isNotStreaming() ) {
        mStreamBk->terminate(true);
    }

    mStatus = Status::Running;
}

void Channel::onSecondaryNotStarting()
{
    mStatus = Status::NotRunning;
    gLog.error(1, QString("Starting back source %1 for channel %2 not starting").arg(mSourceBack).arg(mId) );
}

void Channel::onSecondaryStop()
{
    mStatus = Status::NotRunning;

    gLog.warning(1, QString("Back source %1 for channel %2 stopped").arg(mSourceBack).arg(mId) );

    if( mStream && !mStream->isNotStreaming() ) {

        if( mStream->isBuffering()) {
            mStatus = Status::Starting;
        } else if( mStream->isStreaming()) {
            mStatus = Status::Running;
        }

        mStatus = Status::NotRunning;
    }
}

void Channel::onSecondaryStart()
{
    mStatus = Status::RunningBk;
    gLog.info(1, QString("Started back source %1 for channel %2...").arg(mSourceBack).arg(mId) );
}


//////////////////////////////////////////////////////////////////////
/// Group
//////////////////////////////////////////////////////////////////////

Group::Group(int _id, QString _name) :
    UnitId(_id, _name, &gGroupsConfig)
{
}

Group::Group(int _section) :
    UnitId(_section, &gGroupsConfig)
{
}

void Group::add(int channelId)
{
    mChannels.append(channelId);
}

bool Group::isInside(int channelId)
{
    return mChannels.indexOf(channelId) >= 0;
}

void Group::save(int _section)
{
    UnitId::save(_section);
}

//////////////////////////////////////////////////////////////////////
/// Channel Manager
//////////////////////////////////////////////////////////////////////

void ChannelManager::init()
{
    int delayChannels = gStreamsConfig.Int("delayStart");
    int delay = delayChannels;

    // Load channels
    int channelsCount = gChannelsConfig.Int("count");
    gLog.info(0, QString("Loading %1 channe lentries...").arg(channelsCount) );
    int lastMultiplied = channelsCount + 1;
    for( int i = 0; i < channelsCount; i ++) {

        // multiply channels
        gChannelsConfig.setSection(QSTR(i));

        int multiply = gChannelsConfig.Int("multiply");
        if( multiply <= 0 ) multiply = 1;

        for( int j = 0; j < multiply; j ++ ) {
            Channel* ch = new Channel(i, delay);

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

            mChannels[id] = ch;
            ch->overwriteId( id );

            // do not start streems if delayCannels is < 0
            if( delayChannels >= 0 && ch->isEnabled())
                delay +=  delayChannels;
        }

    }

    gLog.info(0, QString("Loaded %1 channes.").arg(mChannels.count()) );


    // Load groups
    int groupsCount = gGroupsConfig.Int("count");
    gLog.info(0, QString("Loading %1 groups...").arg(groupsCount) );
    for( int i = 0; i < groupsCount; i ++) {
        Group* group = new Group(i);
        mGroups[group->id()] = group;
    }


    // Assign all channels to groups
    foreach( Channel* ch, mChannels) {
        Group* gr = mGroups[ch->group()];
        if( gr ) {
            gr->add(ch->group());
        } else {
            gLog.error(0, QString("Invalid group id (%1) for channel %2").arg(ch->group()).arg(ch->id()) );
        }

    }
}

QList<Channel *> ChannelManager::channelsFromGroup(int groupId)
{
    ChannelList list;

    if( groupId < 0 ) {
        return Tools::mapIntPtr2listPtr<Channel>(mChannels, true);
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

Client* ChannelManager::addClient(int channelId, const QString &_ip, const QString &_agent, QTcpSocket *_socket)
{
    mMutex.lock();

    Channel* ch = channel(channelId);

    if( !ch ) {
        mMutex.unlock();
        gLog.error(0, QString("ChannelManager::addClient(): Channel with id=%1 not found").arg(channelId) );
        return nullptr;
    }

    gLog.info(1, QString("Adding client (%1, %2) to channel %3")
               .arg(_ip).arg(_agent).arg(channelId));

    Client* cl = new Client(channelId, _ip, _agent, _socket );
    mClients[cl->id()] = cl;
    ch->addClient(cl);

    mMutex.unlock();

    return cl;
}

bool ChannelManager::removeClient(int id)
{
    mMutex.lock();

    Q_ASSERT(id);

    Client* cl = mClients[id];
    if( !cl) {
        mMutex.unlock();
        return false;
    }

    Channel* ch = mChannels[cl->channelId()];

    if( ch ) {
        ch->removeClient(cl);
    }

    mClients.remove(cl->id());

    delete cl;

    mMutex.unlock();
    return true;
}

bool ChannelManager::kickClient(int id)
{
    Client* cl = mClients[id];
    if( !cl) {
        return false;
    }

    cl->forceDisconnect();
    return true;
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


#include "parser.h"

bool ChannelManager::importM3u(const QString &path)
{
    bool isOk =true;
    QString str = Tools::readAllUtf8(path, &isOk);
    if( !isOk)
        return false;

    Parser p(str);
    const QString header = p.firstLine();
    if( header != "#EXTM3U" ) {
        gLog.error( 0, QString("Import:Invalid m3u header %1").arg(header) );
        return false;
    }

    p.goAfter('\n');

    gChannelsConfig.resetSection();
    int count = gChannelsConfig.Int("count");
    int countInitial = count;

    while(p.goTo("#EXTINF:", true)) {

        QString line = p.firstLine();

        int index = line.lastIndexOf(',');
        if( index < 0) {
            index = 0;
        }

        QString name = line.right(line.length() - index -1);
        p.goAfter('\n');
        QString path = p.firstLine();

        gChannelsConfig.setSection(QSTR(count++));
        gChannelsConfig.set("enabled", 1);
        gChannelsConfig.set("name", name);
        gChannelsConfig.set("src", path);
        gChannelsConfig.set("group", -1);
    }

    gChannelsConfig.resetSection();
    gChannelsConfig.set("count", count);

    gLog.info(0, QString("Imported %1 channels from %2").arg(count-countInitial).arg(path) );

    return true;
}

QString ChannelManager::exportM3u()
{
    QString result;
    QTextStream ts(&result);

    ts << "#EXTM3U";

    int count = gChannelsConfig.Int("count");

    for( int i = 0; i < count; i ++ ) {
        gChannelsConfig.setSection(QSTR(i));
        ts << "\n#EXTINF:" << gChannelsConfig.Int("id") << "," << gChannelsConfig.String("name") << "\n";
        ts << gChannelsConfig.String("src");
    }

    return result;
}

bool ChannelManager::channelDelete(int id)
{
    Channel* ch = channel(id);
    if( !ch) {
        return false;
    }

    ch->setEnabled(false);

    mChannels.remove(id);

    delete ch;

    return true;
}
