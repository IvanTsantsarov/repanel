#include "logger.h"
#include "macros.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"
#include "client.h"


//////////////////////////////////////////////////////////////////////
/// InitId
//////////////////////////////////////////////////////////////////////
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
}

void UnitId::save(int _section)
{
    mSettings->setSection(QSTR(_section));
    mSettings->set("id", mId );
    mSettings->set("name", mName);
}

void UnitId::toJSon(QTextStream& ts)
{
    ts << "id:" << mId << "," << "name:" << mName;
}


//////////////////////////////////////////////////////////////////////
/// Channel
//////////////////////////////////////////////////////////////////////

Channel::Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool isEnabled) :
    UnitId( _id, _name, &gChannelsConfig )
{
    mSource = _source;
    mSourceBack = _sourceBack;
    mCmd = _cmd;
    mGroup = _group;

    mStream = new ProcessStream(mCmd, this, isEnabled);
}

Channel::Channel(int _section) :
    UnitId(_section, &gChannelsConfig)
{
    mSource = mSettings->String("src");
    mSourceBack = mSettings->String("srcbk");
    mCmd = mSettings->String("cmd");
    mGroup = mSettings->Int("group");

    bool isEnabled = gChannelsConfig.Bool("enabled");
    mStream = new ProcessStream(mCmd, this, isEnabled);
}

void Channel::save(int _section)
{
    UnitId::save(_section);
    mSettings->set("src", mSource);
    mSettings->set("srcbk", mSourceBack);
    mSettings->set("cmd", mCmd);
    mSettings->set("group", mGroup);
}

Client* Channel::addClient(Client *c)
{
    mClients.append(c);
    return c;
}

void Channel::removeClient(Client *c)
{
    mClients.removeOne(c); // trash comment
    // delete c; // trash comment, but crashing - maybe it's from another thread
}

void Channel::sendStream(const QByteArray &data)
{
    foreach(Client* c, mClients) {
        c->sendStream(data);
    }
}

void Channel::toJSon(QTextStream &ts)
{
    UnitId::toJSon(ts);
    ts << ",src:" << mSource << "," << "src_bk:" << mSourceBack << "," << "cmd:" << mCmd << "," << "group:" << mGroup;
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

    mSettings->set( "count", mChannels.count() );

    int i = 0;
    foreach( int id, mChannels) {
        mSettings->set(QString("ch%1").arg(i), id);
        i ++;
    }
}

//////////////////////////////////////////////////////////////////////
/// Channel Manager
//////////////////////////////////////////////////////////////////////

void ChannelManager::init()
{
    // Load channels
    int channelsCount = gChannelsConfig.Int("count");
    gLog.info(0, QString("Loading %1 channels...").arg(channelsCount) );
    for( int i = 0; i < channelsCount; i ++) {
        Channel* channel = new Channel(i);
        mChannels[channel->id()] = channel;
    }

    // Load groups
    int groupsCount = gGroupsConfig.Int("count");
    gLog.info(0, QString("Loading %1 groups...").arg(groupsCount) );
    for( int i = 0; i < groupsCount; i ++) {
        Group* group = new Group(i);
        mGroups[group->id()] = group;
    }
}


Client* ChannelManager::addClient(int channelId, const QString &_ip, const QString &_agent, QTcpSocket *_socket)
{
    Channel* ch = channel(channelId);

    if( !ch ) {
        gLog.error(0, QString("ChannelManager::addClient(): Channel with id=%1 not found").arg(channelId) );
        return nullptr;
    }

    gLog.info(1, QString("Adding client (%1, %2) to channel %3")
               .arg(_ip).arg(_agent).arg(channelId));

    return ch->addClient( new Client(channelId, _ip, _agent, _socket ) );
}

void ChannelManager::removeClient(Client *client)
{
    Q_ASSERT(client);

    Channel* ch = mChannels[client->channelId()];

    if( ch ) {
        ch->removeClient(client);
    }
}

