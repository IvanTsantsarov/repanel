#include "parser.h"

Parser::Parser(const QString &str) :
    mStr(str)
{

}

bool Parser::goTo(const QString &str, bool isAfter)
{
    mIndex = mStr.indexOf(str, mIndex);
    if( mIndex < 0) {
        return false;
    }

    if( isAfter ) {
        mIndex += str.length();
    }

    return true;
}

QString Parser::String(const QString &strStart, const QString &strEnd)
{
    if( !goTo(strStart, true))
        return QString();
    int start = mIndex;

    if( !goTo(strEnd, false))
        return QString();
    int end = mIndex;

    mIndex += strEnd.length();

    return mStr.mid( start, end - start ).trimmed();
}
