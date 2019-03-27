#ifndef GROUP_H
#define GROUP_H

#include "unit_id.h"

class Group : public UnitId
{
    QList<int> mChannels;
public:
    Group(int _groupId, QString _name);
    Group(int _section);
    virtual ~Group(){}

    void add(int channelId);
    void remove(int channelId);
    bool isInside(int channelId);
    void save(int _section);
    QList<int> channels(){ return mChannels; }
    void setName(const QString& newName){ mName = newName; }

    inline int channelsCount() { return mChannels.count(); }
};

#endif // GROUP_H
