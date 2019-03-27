#include "group.h"
#include "settings.h"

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
    if( !mChannels.contains(channelId)) {
        mChannels.append(channelId);
    }
}

void Group::remove(int channelId)
{
    if( mChannels.contains(channelId)) {
        mChannels.removeOne(channelId);
    }
}

bool Group::isInside(int channelId)
{
    return mChannels.indexOf(channelId) >= 0;
}

void Group::save(int _section)
{
    UnitId::save(_section);
}

