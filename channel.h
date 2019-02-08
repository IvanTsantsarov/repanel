#ifndef CHANNEL_H
#define CHANNEL_H

#include <QString>
#include <QList>
#include <QMap>

class Settings;

class UnitId
{
protected:
    int mId = -1;
    QString mName;
    Settings* mSettings = nullptr;
public:
    UnitId(int _id, QString _name, Settings* _settings);
    UnitId(int _section, Settings* _settings);
    virtual ~UnitId(){}

    int id(){ return mId;}
    QString name(){ return mName;}

    bool isValid(){ return mId >= 0; }

    virtual void save(int _section);
};


class ProcessStream;

class Channel : public UnitId
{
    QString mSource;
    QString mSourceBack;
    QString mCmd;
    int mGroup;

    ProcessStream* mStream = nullptr;

public:
    Channel(int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, int _verbose);
    Channel(int _section, int _verbose);

    QString source(){ return mSource; }
    QString sourceBk(){ return mSourceBack; }
    int group(){ return mGroup; }
    void save(int _section);

    ProcessStream* stream(){ return mStream; }
};


typedef QMap<int, Channel*> ChannelsMap;

class Group : public UnitId
{
    ChannelsMap mChannels;
public:
    Group(int _id, QString _name);
    Group(int _section);
    virtual ~Group(){}

    void add(int channel);
    bool isInside(int channel);
    void save(int _section);
};


#endif // CHANNEL_H
