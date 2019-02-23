#include <QSettings>
#include <QFile>
#include "settings.h"
#include "logger.h"

Settings gPanelConfig;
Settings gChannelsConfig;
Settings gGroupsConfig;
Settings gStreamConfig;

QString Settings::path(const QString &name)
{
    return QString("%1/%2").arg(mSection).arg(name);
}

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

    #ifdef QT_DEBUG
        fileIni.remove();
        fileResourceIni.copy(name);
    #else
        if( !fileIni.exists() ) {
            fileResourceIni.copy(name);
        }
    #endif
        fileResourceIni.flush();

        QFile file(name);
        if( !file.exists() ) {
            gLog.warning(0, QString("Settings (config) file not exists: %1").arg(file.fileName()));
        } else {
            QFile::Permissions p = QFile::permissions(name);
            p.setFlag(QFile::WriteOwner, true);
            p.setFlag(QFile::WriteUser , true);
            p.setFlag(QFile::WriteGroup, true);
            p.setFlag(QFile::WriteOther, true);
            QFile::setPermissions(name, p);
        }
    }

    mSettings = new QSettings( name, QSettings::IniFormat );
}

void Settings::clear()
{
    mSettings->clear();
    resetSection();
}

int Settings::Int(const QString &name)
{
    int value = mSettings->value(path(name)).toInt(&mIsOk);

    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int value: %2/%3").arg(name).arg(mSection).arg(name));
    }
    return value;
}

unsigned int Settings::UInt(const QString &name)
{
    unsigned int value = mSettings->value(path(name)).toUInt(&mIsOk);
    if( !mIsOk) {
        gLog.warning(2, QString("Settings: %1, get int value: %2/%3").arg(name).arg(mSection).arg(name));
    }
    return value;
}

QString Settings::String(const QString &name)
{
    mIsOk = true;
    return mSettings->value(path(name)).toString();
}

bool Settings::Bool(const QString &name)
{
    bool value = mSettings->value(path(name)).toBool();
    return value;
}

void Settings::set(const QString &name, const QVariant &value)
{
    mSettings->setValue(path(name), value);
}

QString Settings::toString()
{
    QFile file(mName);
    file.open(QIODevice::ReadOnly);
    return QString::fromUtf8( file.readAll() );
}
