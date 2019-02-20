#ifndef UNIT_ID_H
#define UNIT_ID_H

#include <QObject>
#include <QString>
#include <QJsonObject>

class Settings;

class UnitId : public QObject
{
    Q_OBJECT

protected:

    static int gGlobalId;

    int mId = -1;
    QString mName;
    Settings* mSettings = nullptr;
public:
    UnitId(int _id, QString _name, Settings* _settings);
    UnitId(int _section, Settings* _settings);
    virtual ~UnitId(){}

    inline int id(){ return mId;}
    inline QString name(){ return mName;}
    inline bool isValid(){ return mId >= 0; }

    virtual void save(int _section);
    virtual void fromJson(QJsonObject& json);


    enum struct JsonMode
    {
        Refresh = 0,  // refresh (realtime)
        Page = 1,  // page (on opening page with statistics)
        Set = 2,  // settings (on opening settings page)
        Info = 3  // info (on terminal command)
    };

    virtual QJsonObject toJSon(JsonMode mode = JsonMode::Refresh);
    virtual QString info();
};

#endif // UNIT_ID_H
