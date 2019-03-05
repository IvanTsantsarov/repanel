
#include "tools.h"
#include "logger.h"
#include "macros.h"
#include "group.h"
#include "channel.h"
#include "settings.h"
#include "process_stream.h"
#include "client.h"
#include "server_panel.h"
#include "channel_manager.h"

void Channel::createStreams(int delay)
{
    if( mSource.isEmpty() ) {
        gLog.warning(0, QString("Channel %1 missing source.").arg(mId) );
    }

    deleteStreams();

    mRestartSequenceTimeout = gStreamConfig.Int("delayStart");

    mStream = new ProcessStream( makeStreamCommand(), this, delay );
    connect( mStream, SIGNAL(onStreamNotStarting()), this, SLOT(onPrimaryNotStarting()) );
    connect( mStream, SIGNAL(onStreamStart()), this, SLOT(onPrimaryStart()) );
    connect( mStream, SIGNAL(onStreamStop()), this, SLOT(onPrimaryStop()) );


    if( mSourceBack.isEmpty() ) {
        gLog.warning(0, QString("Channel %1 missing back source.").arg(mId) );
    }

    mStreamBk = new ProcessStream( makeStreamCommand(true), this, -1 );
    connect( mStreamBk, SIGNAL(onStreamNotStarting()), this, SLOT(onSecondaryNotStarting()) );
    connect( mStreamBk, SIGNAL(onStreamStart()), this, SLOT(onSecondaryStart()) );
    connect( mStreamBk, SIGNAL(onStreamStop()), this, SLOT(onSecondaryStop()) );

    mHasStreams = true;
}

void Channel::deleteStreams()
{
    mHasStreams = false;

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
        mStreamBk = nullptr;
    };
}


QString Channel::makeStreamCommand(bool isBackStream)
{
    QString cmd = mCmd;
    cmd.replace( "{src}", isBackStream ? mSourceBack : mSource);
    QString restreamerPath = gStreamConfig.String("restreamerPath");
    if( restreamerPath.isEmpty() ) {
        restreamerPath = "ffmpeg";
    }
    return QString("%1 %2").arg(restreamerPath).arg(cmd);
}

Channel::Channel(ChannelManager *_manager, int _id, QString _name, QString _source, QString _sourceBack, QString _cmd, int _group, bool _isEnabled) :
    UnitId( _id, _name, &gChannelsConfig ),
    mManager( _manager)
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

Channel::Channel(ChannelManager *_manager, int _section, int _delay) :
    UnitId(_section, &gChannelsConfig),
    mManager( _manager)
{
    mIsEnabled = gChannelsConfig.Bool("enabled");

    mCmd = mSettings->String("cmd");
    mGroup = mSettings->Int("group");
    mSource = mSettings->String("src");
    mSourceBack = mSettings->String("srcBk");

    int delay =  mIsEnabled ? _delay : -1;
    createStreams(delay);
}

void Channel::set(QString _name, QString _source, QString _sourceBack, QString _cmd, int _group)
{
    mName = _name;
    mSource = _source;
    mSourceBack = _sourceBack;
    mCmd = _cmd;
    mGroup = _group;

    // restart streams with new settings
    mStream->setCmd(makeStreamCommand(false));
    mStreamBk->setCmd(makeStreamCommand(true));

    if( isEnabled() ) {
        setEnabled(false);
        QTimer::singleShot( gStreamConfig.Int("delayStart"), this, SLOT(onSet()) );
    }
}

void Channel::onSet()
{
    setEnabled(true);
}


Channel::~Channel()
{
    deleteStreams();
}

void Channel::save(int _section)
{
    UnitId::save(_section);
    mSettings->set("enabled", mIsEnabled);
    mSettings->set("cmd", mCmd);
    mSettings->set("group", mGroup);
    mSettings->set("src", mSource);
    mSettings->set("srcBk", mSourceBack);
}

ProcessStream *Channel::activeStream()
{
    if( mHasStreams ) {
        if( mStream->isStreaming() ) {
            return mStream;
        }else if( mStreamBk->isStreaming() ) {
            return mStreamBk;
        }
    }

    return nullptr;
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
        c->sendStream(&data);
    }
}

void Channel::fromJSon(QJsonObject& json)
{
    UnitId::fromJson(json);

    mSource = json["src"].toString();
    mSourceBack = json["src_bk"].toString();
    mCmd = json["args"].toString();

    mGroup = json["group"].toInt();

    bool isOn = json["on"].toBool();

    setEnabled(isOn);
}

QJsonObject Channel::toJSon(JsonMode mode)
{
    QJsonObject json = UnitId::toJSon(mode);

    switch(mode) {
    case JsonMode::Page: { // On loading Page (request param = chP)
        Group* gr = mManager->group(mGroup);
        json["gr"] = gr ? gr->name() : "";
    }

    [[clang::fallthrough]];
    case JsonMode::Info:

        json["txt"] = mStream->inputInfo();
        if( mode == JsonMode::Info ) {
            json["gr"] = mGroup;
            json["enabled"] = mIsEnabled;
        }

    [[clang::fallthrough]];
    case JsonMode::Refresh: {
        // On realtime (refresh) (request param = chR)

        if( mStream->outputBitrateSuffix() != "kbits/s" ) {
            json["br"] = QString( "%1%2").arg(mStream->outputBitrate(), 0, 'f', 1).arg(mStream->outputBitrateSuffix());
        } else {
            json["br"] = QString( "%1").arg(mStream->outputBitrate(), 0, 'f', 1);
        }

        json["st"] = static_cast<int>(mStatus);

        json["cl"] = mClients.count();
        json["cpu"] = mCpuPerc;
        json["mem"] = mMemPerc;

        ProcessStream* stream = activeStream();
        json["ut"] = stream ? stream->uptime() : "";

        if( mode != JsonMode::Info ) {
            break;
        }
    }

    [[clang::fallthrough]];
    case JsonMode::Set:

        json["args"] = mCmd;
        json["src"] = mSource;
        json["srcBk"] = mSourceBack;
        json["gr"] = mGroup;

        break;
    }

    return json;
}

QJsonObject Channel::toJSonUser(UnitId::JsonMode mode, User *user)
{
    Q_ASSERT(user);

    QJsonObject json = toJSon(mode);

    if( mode == JsonMode::Refresh ) {
        if( user->mChanged[User::Changed::InputInfo] ) {
            json["txt"] = mStream->inputInfo();
        }

        json["stc"] = mStatusChanged.read();
    }

    return json;
}


QJsonObject Channel::emptyJson()
{
    QJsonObject json;
    json["id"] = -1;
    json["name"] = QString();
    json["args"] = gStreamConfig.String("restreamerDefaultCmd");
    json["src"] = QString();
    json["srcBk"] = QString();
    json["gr"] = -1;
    return json;
}

void Channel::setEnabled(bool is)
{  
//    if( mIsEnabled == is ) {
//        return;
//    }

    gLog.info( 1, QString("Channel %1 %2").arg(mId).arg(is ? "ENABLED" : "DISABLED") );

    if( is ) {
        mStream->start();
    } else {
        if( mStream->isRunning() ) {
            mStream->terminate(true);
        }

        if( mStreamBk->isRunning() ) {
            mStreamBk->terminate(true);
        }
    }

    mIsEnabled = is;
}

bool Channel::isStreaming()
{
    return mStream->isStreaming() || mStreamBk->isStreaming();
}

void Channel::update()
{

}

void Channel::setStatus(Channel::Status s)
{
    if( s == mStatus) {
        return;
    }

    mStatus = s;

    mStatusChanged.raise();
    /// TODO
    /// Notify all connected users (admins) to panel for changing status
}

//////////////////////////////////////////////////////////////////////////////////////////////////
/// Switching between primary and backup source
///

void Channel::onPrimaryNotStarting()
{
    gLog.warning(1, QString("Primary source %1 for channel %2 not starting.").arg(mSource).arg(mId) );

    if( mIsEnabled ) {
        setStatus( Status::StartingBk );
        mStreamBk->start();
    }else {
        setStatus( Status::NotRunning );
    }
}

void Channel::onPrimaryStop()
{
    gLog.warning(1, QString("Primary source %1 for channel %2 stopped.").arg(mSource).arg(mId) );

    if( mIsEnabled ) {
        setStatus(Status::StartingBk);
        mStreamBk->start();
    } else {
        setStatus( Status::NotRunning );
    }

}

void Channel::onPrimaryStart()
{
    gLog.info(1, QString("Started source %1 for channel %2...").arg(mSource).arg(mId) );

    if( !mStreamBk->isNotStreaming() ) {
        mStreamBk->terminate(true);
    }

    setStatus( Status::Running );
}

void Channel::whenSecondStreamStops()
{
    if( !mIsEnabled ) {
        setStatus( Status::NotRunning );
        return;
    }

    setStatus( Status::Error );
    QTimer::singleShot(mRestartSequenceTimeout, this, SLOT(onSequenceRestart()));
}

void Channel::onSequenceRestart()
{
    if( !mIsEnabled ) {
        setStatus( Status::NotRunning );
        return;
    }

    gLog.info( 1, QString("Channel %1 restaring sequence...").arg(mId) );
    mStream->start();
}


void Channel::onSecondaryNotStarting()
{
    gLog.warning(1, QString("Starting back source %1 for channel %2 not starting").arg(mSourceBack).arg(mId) );

    if( mIsEnabled && !mStream->isStreaming() ) {
        whenSecondStreamStops();
    }
}

void Channel::onSecondaryStop()
{
    gLog.warning(1, QString("Back source %1 for channel %2 stopped").arg(mSourceBack).arg(mId) );

    if( !mStream->isStreaming() ) {
        if( mIsEnabled ) {
            whenSecondStreamStops();
        } else{
            setStatus( Status::NotRunning );
        }
    }
}

void Channel::onSecondaryStart()
{
    setStatus( Status::RunningBk );
    gLog.info(1, QString("Started back source %1 for channel %2...").arg(mSourceBack).arg(mId) );
}


