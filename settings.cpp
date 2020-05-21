#include <QSettings>
#include <QDir>
#include <QFile>
#include "settings.h"
#include "logger.h"
#include "macros.h"


Settings gPanelConfig;
Settings gChannelsConfig;
Settings gGroupsConfig;
Settings gStreamConfig;


Settings::Settings()
{
}

void Settings::restore(bool isOverwrite)
{
    // ovewrite in debug mode
    QFile fileIni(mName);
    QFile fileResourceIni( QString(":/res/conf/%1").arg(mName) );

    if( isOverwrite ) {
        gLog.info(0, QString("Deleting config: %1").arg(fileIni.fileName()));
        fileIni.remove();
    }

    if( !fileIni.exists() ) {
        if( !isOverwrite) {
            gLog.info(0, QString("Config file not exists: %1. Copying from resources...").arg(fileIni.fileName()));
        } else {
            gLog.info(0, QString("Copying config %1 from resources...").arg(fileIni.fileName()));
        }
        fileResourceIni.copy(mName);
    }

    fileResourceIni.flush();

    QFile file(mName);
    if( !file.exists() ) {
        gLog.warning(0, QString("Settings (config) file not exists: %1").arg(file.fileName()));
    } else {
#if QT_OLD_VERSION
        QFile::setPermissions(mName,
             QFileDevice::WriteOwner|
             QFileDevice::WriteUser |
             QFileDevice::WriteGroup|
             QFileDevice::WriteOther|
             QFileDevice::ReadOwner|
             QFileDevice::ReadUser |
             QFileDevice::ReadGroup|
             QFileDevice::ReadOther
                            );
#else
        QFile::Permissions p = QFile::permissions(mName);
        p.setFlag(QFile::ReadOwner, true);
        p.setFlag(QFile::ReadUser , true);
        p.setFlag(QFile::ReadGroup, true);
        p.setFlag(QFile::ReadOther, true);

        p.setFlag(QFile::WriteOwner, true);
        p.setFlag(QFile::WriteUser , true);
        p.setFlag(QFile::WriteGroup, true);
        p.setFlag(QFile::WriteOther, true);
        QFile::setPermissions(mName, p);
#endif

    }
}

void Settings::init(const QString& name)
{
    mName = name;

    QFile fileResourceIni( QString(":/res/conf/%1").arg(mName) );

    if( !fileResourceIni.exists() ) {
        gLog.warning(0, QString("Config (%1) file not exists in settings").arg(fileResourceIni.fileName()));
    };

    restore(false);

    mSettings = new QSettings( mName, QSettings::IniFormat );
}

void Settings::clear()
{
    mSettings->clear();
    resetSection();
}

void Settings::setSection(const QString &section)
{
    if( mIsSection ) {
        mSettings->endGroup();
    }

    mSettings->beginGroup(section);
    mIsSection = true;
}

void Settings::resetSection()
{
    if( mIsSection ) {
        mSettings->endGroup();
    }

    mIsSection = false;
}

int Settings::Int(const QString &name)
{
    int value = mSettings->value(name).toInt(&mIsOk);

    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int value: %2/%3").arg(name).arg(mSettings->group()).arg(name));
    }
    return value;
}

qint64 Settings::Long(const QString &name)
{
    qint64 value = mSettings->value(name).toLongLong(&mIsOk);

    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int64 value: %2/%3").arg(name).arg(mSettings->group()).arg(name));
    }
    return value;
}

unsigned int Settings::UInt(const QString &name)
{
    unsigned int value = mSettings->value(name).toUInt(&mIsOk);
    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int value: %2/%3").arg(name).arg(mSettings->group()).arg(name));
    }
    return value;
}

QString Settings::String(const QString &name)
{
    mIsOk = true;
    return mSettings->value(name).toString();
}

QByteArray Settings::Bytes(const QString &name)
{
    mIsOk = true;
    return mSettings->value(name).toByteArray();
}

bool Settings::Bool(const QString &name)
{
    bool value = mSettings->value(name).toBool();
    return value;
}

bool Settings::exists(const QString &str)
{
    return mSettings->value(str).isValid();
}

void Settings::set(const QString &name, const QVariant &value)
{
    mSettings->setValue(name, value);
}

QString Settings::toString()
{
    QFile file(mName);
    file.open(QIODevice::ReadOnly);
    return QString::fromUtf8( file.readAll() );
}

QString Settings::name()
{
    return mName;
}
