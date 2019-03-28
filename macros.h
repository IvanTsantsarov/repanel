#ifndef MACROS_H
#define MACROS_H

#define QT_OLD_VERSION (QT_VERSION < QT_VERSION_CHECK(5, 10, 0))

#define UINT(__arg__) static_cast<unsigned int>((__arg__))
#define INT(__arg__) static_cast<int>((__arg__))
#define STR(__arg__) QString("%1").arg(__arg__)

#define STR1(__txt__, __arg1__) QString(__txt__ ).arg(__arg1__)
#define STR2(__txt__, __arg1__, __arg2__) QString(__txt__ ).arg(__arg1__).arg(__arg2__)
#define STR3(__txt__, __arg1__, __arg2__, __arg3__) QString(__txt__ ).arg(__arg1__).arg(__arg2__).arg(__arg3__)

#define MapBA QMap<QByteArray, QByteArray>
#define ListBA QList<QByteArray>


#endif // MACROS_H
