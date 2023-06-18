#include <QFileInfo>
#include <QJsonDocument>
#include <QDir>

#include "compress.h"
#include "server_panel.h"
#include "logger.h"
#include "manager.h"
#include "user_panel.h"
#include "macros.h"
#include "settings.h"


// TODO: qCompress is not compatible with Content-Encoding
#define IS_SEND_COMPRESSED_CONTENT false

////////////////////////////////////////////////////////////////////////////////////////////////
/// ServerPanel
////////////////////////////////////////////////////////////////////////////////////////////////


ServerPanel::ServerPanel(QObject* parent)
    : ServerHttp (parent)
{
    mSite = new SitePanel( SITE_DIR, IS_SEND_COMPRESSED_CONTENT );
}

ServerPanel::~ServerPanel()
{
    delete mSite;
    mSite = nullptr;
}

bool ServerPanel::init()
{
    QDir dir(SITE_DIR);
    if( dir.exists()) {
        return mSite->init(false);
    } else {
        return mSite->init(true);
    }
}

bool ServerPanel::listen(Manager* _manager, const QString& defaultIP)
{
    mManager = _manager;
    return ServerHttp::listen( &gPanelConfig, defaultIP );
}

UserHttp *ServerPanel::createNewUser(const SessionHttp& _session)
{
    return new UserPanel(this, _session);
}

////////////////////////////////////////////////////////////////////////////////////////////////
/// SitePanel
////////////////////////////////////////////////////////////////////////////////////////////////


SitePanel::SitePanel(const QString &dir, bool isSendCompressed) :
    SiteHttp(dir, isSendCompressed)
{
    mCompress = new Compress;
}

SitePanel::~SitePanel()
{
    delete mCompress;
    mCompress = nullptr;
}

bool SitePanel::init(bool useCompressed)
{
    mIsUseCompessed = useCompressed;

#ifdef QT_DEBUG
    // make compression of the site
    gLog.info( 1, STR1("Inflating \"%1\"", siteDir()) );
    if( mCompress->inflateInFile( siteDir(), "../repanel/res/site.comp", true) ){
        gLog.info( 1, "Inflated in \"../repanel/res/site.comp\"");
        gLog.info( 1, "Now you must build again to include compressed site into the resources" );
    } else {
        gLog.warning( 0, "Error inflating - maybe directory is missing. Will use site from the resources...");
        // read compressed files from resources
        if( !mCompress->deflate(":/res/site.comp", true) ) {
            gLog.error( 0, "*** Error deflating \":/res/site.comp\"!" );
            return false;
        }
    }
#else
    if( !QFile::exists(SITE_FILE) ) {
        // read compressed files from resources
        if( !mCompress->deflate(":/res/site.comp", true) ) {
            gLog.error( 0, "*** Error deflating \":/res/site.comp\"!" );
            return false;
        }
    }
#endif
    if( mIsUseCompessed ) {
        gLog.info(0, "* Using compressed site:" SITE_FILE );
    } else {
        gLog.info(0, STR1("* Using site from directory: %1", siteDir()) );
    }



    return true;
}

QByteArray SitePanel::readFile(const QString &path, bool *isOk)
{
    if( mIsUseCompessed ) {
        return mCompress->file(path, isOk);
    }

    return SiteHttp::readFile(path, isOk);
}


bool SitePanel::dumpFAT(const QString &destDir)
{
    return mCompress->dump(destDir);
}

bool SitePanel::loadFAT(const QString &srcDir, const QString &fatFile)
{
    return mCompress->load( srcDir, fatFile );
}

