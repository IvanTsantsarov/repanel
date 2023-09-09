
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
#include "os.h"
#include "channel.h"
#include "uptime.h"

quint64 Channel::mMaxMem = 0;

void Channel::createStreams()
{
    if( mSource.isEmpty() ) {
        gLog.warning(0, QString("Channel %1 missing source.").arg(mId) );
    }

    deleteStreams();

    mUpTime = new UpTime(true, false);

    mRestartSequenceTimeout = gStreamConfig.Int("delayStart");

    mStream = new ProcessStream( makeStreamCommand(), this );
    connect( mStream, SIGNAL(onStreamStart()), this, SLOT(onPrimaryStart()) );
    connect( mStream, SIGNAL(onStreamStarting()), this, SLOT(onPrimaryStarting()) );
    connect( mStream, SIGNAL(onStreamStop()), this, SLOT(onPrimaryStop()) );

    if( mSourceBack.isEmpty() ) {
        gLog.warning(0, QString("Channel %1 missing back source.").arg(mId) );
    }

    mStreamBk = new ProcessStream( makeStreamCommand(true), this );
    connect( mStreamBk, SIGNAL(onStreamStart()), this, SLOT(onSecondaryStart()) );
    connect( mStreamBk, SIGNAL(onStreamStarting()), this, SLOT(onSecondaryStarting()) );
    connect( mStreamBk, SIGNAL(onStreamStop()), this, SLOT(onSecondaryStop()) );

    mHasStreams = true;
}

void Channel::deleteStreams()
{
    mHasStreams = false;

    if( mUpTime) {
        delete mUpTime;
        mUpTime = nullptr;
    }

    if( mStream ) {
        disconnect( mStream, SIGNAL(onStreamStart()), this, SLOT(onPrimaryStart()) );
        disconnect( mStream, SIGNAL(onStreamStarting()), this, SLOT(onPrimaryStarting()) );
        disconnect( mStream, SIGNAL(onStreamStop()), this, SLOT(onPrimaryStop()) );
        delete mStream;
        mStream = nullptr;
    }

    if( mStreamBk ) {
        disconnect( mStreamBk, SIGNAL(onStreamStart()), this, SLOT(onSecondaryStart()) );
        disconnect( mStreamBk, SIGNAL(onStreamStarting()), this, SLOT(onSecondaryStarting()) );
        disconnect( mStreamBk, SIGNAL(onStreamStop()), this, SLOT(onSecondaryStop()) );
        delete mStreamBk;
        mStreamBk = nullptr;
    };
}


QString Channel::makeStreamCommand(bool isBackStream)
{
    QString cmd = mCmd;
    cmd.replace( "{src}", isBackStream ? mSourceBack : mSource);
    return QString("%1 %2").arg(mManager->restreamePath()).arg(cmd);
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

    createStreams();

    // save channels if created with this constructor
    int section = gChannelsConfig.Int("count");
    save(section);
    gChannelsConfig.set("count", section + 1);

    gLog.info(0, QString(" * New channel with id=%1 added and saved as last sections in %2").arg(_id).arg(CHANNELS_CONFIG_NAME) );
}

Channel::Channel(ChannelManager *_manager, int _section) :
    UnitId(_section, &gChannelsConfig),
    mManager( _manager)
{
    mIsEnabled = gChannelsConfig.Bool("enabled");

    mCmd = mSettings->String("cmd");
    mGroup = mSettings->Int("group");
    mSource = mSettings->String("src");
    mSourceBack = mSettings->String("srcBk");

    createStreams();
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
        stop();
        QTimer::singleShot( gStreamConfig.Int("delayStart"), this, SLOT(onSet()) );
    }
}

void Channel::onSet()
{
    setEnabled(true);
}


Channel::~Channel()
{
    mClients.clear();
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



bool Channel::isAboutToStart()
{
    return mStream->isAboutToStart() || mStreamBk->isAboutToStart();
}

bool Channel::isStarting()
{
    return mStream->isStarting() || mStreamBk->isStarting();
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
    mCmd = json["args"].toString();

    mGroup = json["group"].toInt();

    bool isOn = json["on"].toBool();

    setEnabled(isOn);
}

QJsonObject Channel::toJSon(JsonMode mode)
{
    QJsonObject json = UnitId::toJSon(mode);
    ProcessStream* stream = activeStream();


    switch(mode) {
    case JsonMode::Page: { // On loading Page (request param = chP)
        Group* gr = mManager->group(mGroup);
        json["gr"] = gr ? gr->name() : "";
    }

    [[clang::fallthrough]];
    case JsonMode::Info:

        if( stream ) {
            json["txt"] = stream->inputInfo();
        }else {
            json["txt"] = mCurrentStream ? mCurrentStream->stderrString(HTML_BREAK) : "<no stream>";
        }

        if( mode == JsonMode::Info ) {
            json["gr"] = mGroup;
            json["enabled"] = mIsEnabled;
        }

    [[clang::fallthrough]];
    case JsonMode::Refresh: {
        // On realtime (refresh) (request param = chR)

        if( mStream->outputBitrateSuffix() != "kbits/s" ) {
            json["br"] = QString( "%1%2").arg(stream ? stream->outputBitrate() : 0.0, 0, 'f', 1).arg(mStream->outputBitrateSuffix());
        } else {
            json["br"] = QString( "%1").arg(stream ? stream->outputBitrate() : 0.0, 0, 'f', 1);
        }

        json["fps"] = QString( "%1").arg(stream ? stream->outputFPS() : 0);
        json["q"] = QString( "%1").arg(stream ? stream->outputQ() : 0.0, 0, 'f', 1);
        json["sp"] = QString( "%1").arg(stream ? stream->outputSpeed() : 0.0, 0, 'f', 2);

        json["st"] = static_cast<int>(mStatus);

        json["cl"] = mClients.count();
        json["cpu"] = mCpuPerc;
        json["mem"] = Tools::ebibytesString(mMem);

        json["ut"] = stream && stream->isStreaming() ? mUpTime->string() : "";

        json["args"] = mCmd;

        if( mode != JsonMode::Info ) {
            break;
        }
    }

    [[clang::fallthrough]];
    case JsonMode::Set:

        json["src"] = mSource;
        json["srcBk"] = mSourceBack;
        json["gr"] = mGroup;
        json["args"] = mCmd;
        break;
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

void Channel::stop()
{
    if( mStream->isRunning() ) {
        mStream->terminate(true);
    }

    if( mStreamBk->isRunning() ) {
        mStreamBk->terminate(true);
    }
}

bool Channel::hasAliveProcess()
{
    if( mStream && mStream->isAlive())
        return true;

    if( mStreamBk && mStreamBk->isAlive())
        return true;

    return false;
}

void Channel::initStatic()
{
    mMaxMem = gStreamConfig.Long("maxMem");
    if( !mMaxMem ) {
        mMaxMem = 1024*1024*1024;
    }else {
        mMaxMem *= 1024*1024;
    }
}

void Channel::setEnabled(bool is)
{  
    gLog.info( 1, QString("Channel %1 %2").arg(mId).arg(is ? "ENABLED" : "DISABLED") );

    mIsEnabled = is;

    if( is ) {
        startDelayed(true);
    } else {
        stop();
    }
}

bool Channel::isStreaming()
{
    return mStream->isStreaming() || mStreamBk->isStreaming();
}

void Channel::updateStat(unsigned long long allMem)
{
    ProcessStream * stream = activeStream();

    if( stream ) {
        unsigned long long mem;

        stream->stats(mCpuPerc, mem);

        // if consumed by the stream memory is above thos in stream.ini
        // kill the stream
        if( (quint64)mem > mMaxMem ) {
            gLog.error(0, STR1("Stream %1 memory above maximum. Restaring stream...", stream->describe()) );
            stream->kill();
            startDelayed(true);
        }

        mMemPerc = static_cast<int>( 100ULL * mem / allMem );
        mMem = mem;
    } else {
        mMemPerc = 0.0;
        mCpuPerc = 0.0;
        mCpuPrev = 0;
        mMem = 0;
    }
}

void Channel::setStatus(Channel::Status s)
{
    if( s == mStatus) {
        return;
    }

    mStatus = s;
}

void Channel::startDelayed(bool isMainStream)
{
    mCurrentStream = isMainStream ? mStream : mStreamBk;

    if( mCurrentStream == mStreamBk && mSourceBack.isEmpty() ) {
//        gLog.debug(0, STR1("Back stream %1 will not start. Source is empty.", mId) );
//        stop();
//        return;
    }

    mStatus = isMainStream ? Status::AboutToStart : Status::AboutToStartBk;
    int delay = mManager->calculateStartDelay(this);
    mCurrentStream->start(delay);
    gLog.debug(0, STR2("%1 start delayed %2", isMainStream ? "Main stream" : "Back stream", delay) );

}

//////////////////////////////////////////////////////////////////////////////////////////////////
/// Switching between primary and backup source
///
void Channel::onPrimaryStart()
{
    gLog.info(1, QString("Started source %1 for channel %2...").arg(mSource).arg(mId) );

    if( mStreamBk->isRunning() ) {
        gLog.info(1, QString("Source Back stopping to proceed with main source channel %2...").arg(mId) );
        mStreamBk->terminate(true);
    }

    mUpTime->reset();
    setStatus( Status::Running );
}

void Channel::onPrimaryStarting()
{
    gLog.info(1, QString("Starting source %1 for channel %2...").arg(mSource).arg(mId) );
    setStatus( Status::Starting);
}

void Channel::onPrimaryStop()
{
    gLog.warning(1, QString("Source %1 for channel %2 stopped.").arg(mSource).arg(mId) );

    if( mIsEnabled ) {
        startDelayed(false);
    } else {
        setStatus( Status::NotRunning );
    }
}

//////////////////////////////////////////////////////////////////////////////////////////////////
void Channel::onSecondaryStart()
{
    mUpTime->reset();
    setStatus( Status::RunningBk );
    gLog.info(1, QString("Started Back source %1 for channel %2...").arg(mSourceBack).arg(mId) );
}

void Channel::onSecondaryStarting()
{
    setStatus( Status::StartingBk);
    gLog.info(1, QString("Starting Back source %1 for channel %2...").arg(mSourceBack).arg(mId) );
}

void Channel::onSecondaryStop()
{
    if( !mIsEnabled ) {
        setStatus( Status::NotRunning );
        return;
    }

    gLog.warning(1, QString("Back source %1 for channel %2 stopped. Restarting sequence called...").arg(mSourceBack).arg(mId) );

    setStatus( Status::Error );
    QTimer::singleShot(mRestartSequenceTimeout, this, SLOT(onSequenceRestart()));
}

//////////////////////////////////////////////////////////////////////////////////////////////////
void Channel::onSequenceRestart()
{
    if( !mIsEnabled ) {
        setStatus( Status::NotRunning );
        return;
    }

    gLog.info( 1, QString("Channel %1 restaring sequence and kicking all the clients").arg(mId) );

    // kick all clients
    foreach( Client* cl, mClients) {
        cl->kick();
    }

    startDelayed(true);
}

int Channel::cpuPerc()
{
    return mCpuPerc;
}


int Channel::memPerc()
{
    return mMemPerc;
}
