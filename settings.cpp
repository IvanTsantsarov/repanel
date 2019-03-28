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

void Settings::init(const QString& name, bool restoreFromResouces)
{
    mName = name;

    if( restoreFromResouces ) {
        // ovewrite in debug mode
        QFile fileIni(name);
        QFile fileResourceIni( QString(":/res/conf/%1").arg(name) );

        if( !fileResourceIni.exists() ) {
            gLog.warning(0, QString("Settings (config) file not exists in settings: %1").arg(fileResourceIni.fileName()));
        }


    #ifdef OVERWRITE_SETTINGS
        gLog.info(0, QString("Deleting Settings (config): %1").arg(fileIni.fileName()));
        fileIni.remove();
    #endif

        if( !fileIni.exists() ) {
            gLog.info(0, QString("Settings (config) file not exists: %1. Copying from resources...").arg(fileIni.fileName()));
            fileResourceIni.copy(name);
        }

        fileResourceIni.flush();

        QFile file(name);
        if( !file.exists() ) {
            gLog.warning(0, QString("Settings (config) file not exists: %1").arg(file.fileName()));
        } else {
#if QT_OLD_VERSION
            QFile::setPermissions(name,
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
            QFile::Permissions p = QFile::permissions(name);
            p.setFlag(QFile::ReadOwner, true);
            p.setFlag(QFile::ReadUser , true);
            p.setFlag(QFile::ReadGroup, true);
            p.setFlag(QFile::ReadOther, true);

            p.setFlag(QFile::WriteOwner, true);
            p.setFlag(QFile::WriteUser , true);
            p.setFlag(QFile::WriteGroup, true);
            p.setFlag(QFile::WriteOther, true);
            QFile::setPermissions(name, p);
#endif

        }
    }

    mSettings = new QSettings( name, QSettings::IniFormat );
}

void Settings::clear()
{
    mSettings->clear();
    resetSection();
}

void Settings::setSection(const QString &section)
{
    mSettings->endGroup();
    mSettings->beginGroup(section);
}

void Settings::resetSection()
{
    mSettings->endGroup();
}

int Settings::Int(const QString &name)
{
    int value = mSettings->value(name).toInt(&mIsOk);

    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int value: %2/%3").arg(name).arg(mSettings->group()).arg(name));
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
