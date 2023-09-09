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
    mSite = new SitePanel( IS_SEND_COMPRESSED_CONTENT );
}

ServerPanel::~ServerPanel()
{
    delete mSite;
    mSite = nullptr;
}

bool ServerPanel::init()
{
    return mSite->init();
}

bool ServerPanel::listen(Manager* _manager)
{
    mManager = _manager;
    return ServerHttp::listen( &gPanelConfig);
}

UserHttp *ServerPanel::createNewUser(const SessionHttp& _session)
{
    return new UserPanel(this, _session);
}

////////////////////////////////////////////////////////////////////////////////////////////////
/// SitePanel
////////////////////////////////////////////////////////////////////////////////////////////////


SitePanel::SitePanel(bool isSendCompressed) :
    SiteHttp(isSendCompressed)
{
    mCompress = new Compress;
}

SitePanel::~SitePanel()
{
    delete mCompress;
    mCompress = nullptr;
}

bool SitePanel::init()
{
#ifdef QT_DEBUG
    // make compression of the site
    gLog.info( 1, STR1("Inflating \"%1\"", SITE_DIR) );
    gLog.answer(STR2("Creating %1 from %2...", SITE_DIR, SITE_FILE ) );
    if( mCompress->inflateInFile( SITE_DIR, SITE_FILE, true) ){
        gLog.info( 1, STR1("Inflated in %1", SITE_FILE) );
        gLog.answer( "Now you must build again to include compressed site into the resources" );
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
            gLog.error( 0, "*** Error deflating comp file from resources!" );
            return false;
        }else {
            gLog.info(0, "* Using compressed site from resources." );
        }
    }
#endif

    QDir dirSite(SITE_DIR);
    mIsUseCompessed = !dirSite.exists();

    if( mIsUseCompessed ) {
        gLog.info(0, "* Using compressed file:" SITE_FILE );
    } else {
        gLog.info(0, "* Using site from directory: " SITE_DIR );
    }

    QString version = QString::fromLatin1(  mCompress->file("version") );
    gLog.info(0, STR1("Site version is %1", version));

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

