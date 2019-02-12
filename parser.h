#ifndef PARSER_H
#define PARSER_H

#include <QTextStream>
#include <QString>

class Parser
{
    const QString& mStr;
    int mIndex = 0;
public:
    Parser(const QString& str);

    int index(){ return mIndex; }
    bool isError(){ return mIndex < 0; }

    bool goTo(const QString& str, bool isAfter = false);

    QString String( const QString& strStart, const QString& strEnd );

    // int Int( const QString& strStart, const QString& strEnd );
    template<typename T>
    T value( const QString& strStart, const QString& strEnd ) {
        QString str = String(strStart, strEnd);
        QTextStream ts(&str);
        T result = 0;
        ts >> result;
        return result;
    }

    int Int(const QString& strStart, const QString& strEnd){ return value<int>(strStart, strEnd); }
    uint UIint(const QString& strStart, const QString& strEnd){ return value<uint>(strStart, strEnd); }
    float Float(const QString& strStart, const QString& strEnd){ return value<float>(strStart, strEnd); }
};

#endif // PARSER_H
