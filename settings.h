#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QVariant>

#define SETTINGS_NAME "config.ini"
#define CHANNELS_NAME "channels.ini"
#define GROUPS_NAME "groups.ini"
#define STREAMS_NAME "streams.ini"

class QSettings;
class Settings : public QObject
{
    Q_OBJECT

    QSettings* mSettings;
    QString mSection;
    QString path(const QString& name);
    bool mIsOk = true;
    QString mName;
public:
    Settings();

    void init(const QString &name, bool restoreFromResouces);

    void setSection( const QString& section ){ mSection = section; }
    void resetSection(){ mSection = ""; }

    int Int( const QString& name );
    unsigned int UInt( const QString& name );
    QString String( const QString& name );

    void set(const QString& name, const QVariant& value);
    bool isOk(){ return mIsOk; }

    QSettings* settings(){ return mSettings; }
    QString toString();
};

extern Settings gPanelConfig;
extern Settings gChannelsConfig;
extern Settings gGroupsConfig;
extern Settings gStreamsConfig;

#endif // SETTINGS_H
