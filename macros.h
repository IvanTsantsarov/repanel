#ifndef MACROS_H
#define MACROS_H

#define QT_4 (QT_VERSION < QT_VERSION_CHECK(5, 10, 0))
#define QT_5 (QT_MAJOR_VERSION == 5)

#define UINT(__arg__) static_cast<unsigned int>((__arg__))
#define INT(__arg__) static_cast<int>((__arg__))
#define STR(__arg__) QString("%1").arg(__arg__)

#define STR1(__txt__, __arg1__) QString(__txt__ ).arg(__arg1__)
#define STR2(__txt__, __arg1__, __arg2__) QString(__txt__ ).arg(__arg1__).arg(__arg2__)
#define STR3(__txt__, __arg1__, __arg2__, __arg3__) QString(__txt__ ).arg(__arg1__).arg(__arg2__).arg(__arg3__)

#define HTML_BREAK "<br/>"

#define MapBA QMap<QByteArray, QByteArray>
#define ListBA QList<QByteArray>

#define SITE_DIR "../../repanel/site"
#define SITE_FILE_NAME "site.comp"
#define SITE_FILE "../../repanel/res/" SITE_FILE_NAME

#endif // MACROS_H
