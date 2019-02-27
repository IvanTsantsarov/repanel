#include "unit_id.h"
#include "settings.h"
#include "macros.h"
#include "tools.h"

int UnitId::gGlobalId = 10;

UnitId::UnitId(int _id, QString _name, Settings *_settings) :
    mId(_id),
    mName(_name),
    mSettings(_settings)
{
    Q_ASSERT(_settings);
}

UnitId::UnitId(int _section, Settings *_settings)
{
    Q_ASSERT(_settings);

    mSettings = _settings;
    mSettings->setSection(STR(_section));

    mId = mSettings->Int("id");
    mName = mSettings->String("name");

    // get greatest id if loading from INI file
    if( gGlobalId < mId )
        gGlobalId = mId;
}

void UnitId::save(int _section)
{
    mSettings->setSection(STR(_section));
    mSettings->set("id", mId );
    mSettings->set("name", mName);
}

void UnitId::fromJson(QJsonObject &json)
{
    mName = json["name"].toString();
#if QT_LAST_VERSION
    mId = json["id"].toInt();
#else
    mId = json.value("group").toVariant().toInt();
#endif

    if( mId < 0 ) {
        // if mId < 0 - generate some
        mId = ++ gGlobalId;
    }
}

QJsonObject UnitId::toJSon(JsonMode mode)
{
    QJsonObject json;

    json["id"] = mId;

    if( mode != JsonMode::Refresh ) {
        json["name"] = mName;
    }

    return json;
}

QString UnitId::info()
{
    QString str = Tools::json2str(toJSon(JsonMode::Info), false);
    return str.replace("{", "").replace("}", "").replace(" ", "").replace(",", "");
}


