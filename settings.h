#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QVariant>

#define PANEL_CONFIG_NAME "panel.ini"
#define CHANNELS_CONFIG_NAME "channels.ini"
#define GROUPS_CONFIG_NAME "groups.ini"
#define STREAMS_CONFIG_NAME "stream.ini"

class QSettings;
class Settings : public QObject
{
    Q_OBJECT

    bool mIsSection = false;
    QSettings* mSettings;
    QString path(const QString& name);
    bool mIsOk = true;
    QString mName;
public:
    Settings();

    void init(const QString &name);
    void clear();

    void restore(bool isOverwrite);

    void setSection( const QString& section );
    void resetSection();

    int Int( const QString& name );
    qint64 Long( const QString& name );
    unsigned int UInt( const QString& name );
    QString String( const QString& name );
    QByteArray Bytes( const QString& name );
    bool Bool(const QString& name );

    bool exists(const QString& str);

    void set(const QString& name, const QVariant& value);
    bool isOk(){ return mIsOk; }

    QSettings* settings(){ return mSettings; }
    QString toString();

    QString name();
};

extern Settings gPanelConfig;
extern Settings gChannelsConfig;
extern Settings gGroupsConfig;
extern Settings gStreamConfig;

#endif // SETTINGS_H
