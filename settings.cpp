#include <QSettings>
#include <QFile>
#include "settings.h"
#include "logger.h"

#define SETTINGS_NAME "config.ini"

Settings gConf;

QString Settings::path(const QString &name)
{
    return QString("%1/%2").arg(mGroup).arg(name);
}

Settings::Settings()
{
}

void Settings::init()
{
    // ovewrite in debug mode
    QFile fileIni(SETTINGS_NAME);
    QFile fileResourceIni(":/res/" SETTINGS_NAME);

    if( !fileResourceIni.exists() ) {
        gLog.warning(QString("Settings (config) file not exists in settings: %1").arg(fileResourceIni.fileName()));
    }

#ifdef QT_DEBUG
    fileIni.remove();
    fileResourceIni.copy(SETTINGS_NAME);
#else
    if( !fileIni.exists() ) {
        fileResourceIni.copy(SETTINGS_NAME);
    }
#endif
    fileResourceIni.flush();

    QFile file(SETTINGS_NAME);
    if( !file.exists() ) {
        gLog.warning(QString("Settings (config) file not exists: %1").arg(file.fileName()));
    }

    mSettings = new QSettings( SETTINGS_NAME, QSettings::IniFormat);
}

int Settings::Int(const QString &name)
{
    int value = mSettings->value(path(name)).toInt(&mIsOk);
    if( !mIsOk) {
        gLog.error(QString("Settings: %1, get int value: %2"));
    }
    return value;
}

unsigned int Settings::UInt(const QString &name)
{
    unsigned int value = mSettings->value(path(name)).toUInt(&mIsOk);
    if( !mIsOk) {
        gLog.error(QString("Settings: %1, get uint value: %2"));
    }
    return value;
}

QString Settings::String(const QString &name)
{
    mIsOk = true;
    return mSettings->value(path(name)).toString();
}

void Settings::set(const QString &name, const QVariant &value)
{
    mSettings->setValue(path(name), value);
}
