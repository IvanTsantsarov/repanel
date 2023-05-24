#ifndef PARSER_H
#define PARSER_H

#include <QTextStream>
#include <QString>
#include <QRegularExpression>

class Parser
{
    const QString& mStr;
    const int mLength;

    int mIndex = 0;

    bool skipEmpty();
public:
    Parser(const QString& str);

    int index(){ return mIndex; }
    bool isError(){ return mIndex < 0; }

    bool increment();

    bool goTo(const QRegularExpression& regEx);
    bool goTo(const QString& str, bool isAfter = false);
    bool goAfter(const QChar ch, int howManyTimes = 1); // -1: goto last

    bool skipSpaceChunks(int howManyTimes);

    QString String( const QString& strStart, const QString& strEnd );

    template<typename T>
    static inline T toValue(QString& str) {
        QTextStream ts(&str);
        T value;
        ts >> value;
        return value;
    }


    template<typename T>
    T value( const QString& strStart, const QString& strEnd ) {
        QString str = String(strStart, strEnd);
        return toValue<T>(str);
    }

    int Int(const QString& strStart, const QString& strEnd){ return value<int>(strStart, strEnd); }
    uint UIint(const QString& strStart, const QString& strEnd){ return value<uint>(strStart, strEnd); }
    float Float(const QString& strStart, const QString& strEnd){ return value<float>(strStart, strEnd); }

    QString firstString();
    QString firstChunk();

    template<typename T>
    T firstValue() {
        QString str = firstString();
        QTextStream ts(&str);
        T result;
        ts >> result;
        return result;
    }

    int firstInt(){ return firstValue<int>(); }
    float firstFloat(){ return firstValue<float>(); }
    double firstDouble(){ return firstValue<double>(); }

    bool exists(const QString& str);
    bool exists(const QRegularExpression& regExp);

    QString tillChar(const QChar ch);

    QString remains(){ return mStr.right(mLength - mIndex); }

    QString firstLine();
};



#endif // PARSER_H
