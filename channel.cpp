#include "macros.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"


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

//////////////////////////////////////////////////////////////////////
/// Channel
//////////////////////////////////////////////////////////////////////


Channel::Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, int _verbose) :
    UnitId( _id, _name, &gChannelsConfig )
{
    mSource = _source;
    mSourceBack = _sourceBack;
    mCmd = _cmd;
    mGroup = _group;

    mStream = new ProcessStream(mCmd, this, _verbose);
}

Channel::Channel(int _section, int _verbose) :
    UnitId(_section, &gChannelsConfig)
{
    mSource = mSettings->String("src");
    mSourceBack = mSettings->String("srcbk");
    mCmd = mSettings->String("cmd");
    mGroup = mSettings->Int("group");

    mStream = new ProcessStream(mCmd, this, _verbose);
}

void Channel::save(int _section)
{
    UnitId::save(_section);
    mSettings->set("src", mSource);
    mSettings->set("srcbk", mSourceBack);
    mSettings->set("cmd", mCmd);
    mSettings->set("group", mGroup);
}


Group::Group(int _id, QString _name) :
    UnitId(_id, _name, &gGroupsConfig)
{
}

Group::Group(int _section) :
    UnitId(_section, &gGroupsConfig)
{
}

void Group::save(int _section)
{
    UnitId::save(_section);

    mSettings->set( "channels", mChannels.count() );

    int i = 0;
    for( ChannelsMap::iterator it = mChannels.begin(); it != mChannels.end(); it ++, i ++) {
        mSettings->set(QString("ch%1").arg(i), it.key());
    }
}
