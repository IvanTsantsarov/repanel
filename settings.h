#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>

#define SETTINGS_NAME "config.ini"

class QSettings;
class Settings : public QObject
{
    Q_OBJECT

    QSettings* mSettings;
    QString mGroup;
    QString path(const QString& name);
    bool mIsOk = true;
public:
    Settings();

    void init();

    void setGroup( const QString& group ){ mGroup = group; }
    void resetGroup(){ mGroup = ""; }

    int Int( const QString& name );
    unsigned int UInt( const QString& name );
    QString String( const QString& name );

    void set(const QString& name, const QVariant& value);
    bool isOk(){ return mIsOk; }

    QSettings* settings(){ return mSettings; }
};

extern Settings gConf;

#endif // SETTINGS_H
