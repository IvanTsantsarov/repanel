#include "parser.h"

#define PARSER_CHECK_LENGTH( __return__ )  if( mIndex >= mLength ) { mIndex = -1; return __return__; }
#define PARSER_CHECK_INDEX( __return__ )  if( mIndex < 0 ) { return __return__; }


Parser::Parser(const QString &str) :
    mStr(str), mLength(str.length())
{
    if( !mLength ) {
        mIndex = -1;
    }
}

bool Parser::increment()
{
    PARSER_CHECK_INDEX(false);
    mIndex ++;
    PARSER_CHECK_INDEX(false);
    return true;
}


bool Parser::skipEmpty()
{
    PARSER_CHECK_INDEX(false);

    while( mIndex < mLength && (' ' == mStr[mIndex]) ) { mIndex++; }

    PARSER_CHECK_LENGTH(false);
    return true;
}

bool Parser::goTo(const QRegularExpression &regEx)
{
    PARSER_CHECK_INDEX(false);
    mIndex = mStr.indexOf(regEx, mIndex);
    PARSER_CHECK_INDEX(false);

    return true;
}

bool Parser::goTo(const QString &str, bool isAfter)
{
    PARSER_CHECK_INDEX(false);

    mIndex = mStr.indexOf(str, mIndex);
    PARSER_CHECK_INDEX(false);

    if( isAfter ) {
        mIndex += str.length();
    }

    PARSER_CHECK_LENGTH(false);
    return true;
}

bool Parser::goAfter(const QChar ch, int howManyTimes)
{
    PARSER_CHECK_INDEX(false);

    if( howManyTimes < 0) {

        int lastPos = -1;
        int index = mIndex;
        while( index < mLength) {
            if( ch == mStr[index] ) {
                lastPos = index;
            }
            index ++;
        }

        if( lastPos < 0 ) {
            return false;
        }

        mIndex = index + 1;

        PARSER_CHECK_LENGTH(false);
        return true;
    }

    int count = 0;
    while( (mIndex < mLength) && (count < howManyTimes) ) {
        if( ch == mStr[mIndex] ) {
            count ++;
        }

        mIndex ++;
    }

    PARSER_CHECK_LENGTH(false);
    return true;
}

bool Parser::skipSpaceChunks(int howManyTimes)
{
    PARSER_CHECK_INDEX(false);

    int count = 0;
    while( (mIndex < mLength) ) {
        if( isspace(mStr[mIndex].toLatin1()) ) {
            count ++;
            do{
                mIndex ++;
            }while (mIndex < mLength && isspace(mStr[mIndex].toLatin1()) );

            if( count >= howManyTimes ) {
                break;
            }
        }

        mIndex ++;
    }

    PARSER_CHECK_LENGTH(false);
    return true;

}

QString Parser::String(const QString &strStart, const QString &strEnd)
{
    PARSER_CHECK_INDEX(QString());

    if( !strStart.isEmpty() ){
        if( !goTo(strStart, true) ) {
            return QString();
        }
    }
    int start = mIndex;

    if( !goTo(strEnd, false))
        return QString();
    int end = mIndex;

    mIndex += strEnd.length();

    return mStr.mid( start, end - start ).trimmed();
}

QString Parser::firstString()
{
    PARSER_CHECK_INDEX(QString());

    while( mIndex < mLength && !isalnum( mStr[mIndex].toLatin1()) ) { mIndex++; }
    int start = mIndex;

    bool isNumber = false;
    if( mIndex < (mLength-1) ) {
        isNumber = isdigit( mStr[mIndex].toLatin1() );
        mIndex ++;
    }else {
        mIndex = -1;
        return QString();
    }

    while( (mIndex < mLength) ) {

        const QChar ch = mStr[mIndex];

        if( isNumber ) {
            if( !isdigit( ch.toLatin1()) && ('.' != ch) ) break;
        }else {
            if( !isalnum(ch.toLatin1()) ) break;
        }

        mIndex++;
    }

    return mStr.mid(start, mIndex - start);
}

QString Parser::firstChunk()
{
    PARSER_CHECK_INDEX(QString());

    while( mIndex < mLength ) {
        if( isgraph(mStr[mIndex].toLatin1()) ) break;
        mIndex ++;
    }

    PARSER_CHECK_LENGTH(QString());

    int start = mIndex;
    while( mIndex < mLength ) {
        if( !isgraph(mStr[mIndex].toLatin1()) ) break;
        mIndex ++;
    }

    return mStr.mid(start, mIndex - start);
}

bool Parser::exists(const QString &str)
{
    return mStr.indexOf(str) >= 0;
}

bool Parser::exists(const QRegularExpression &regExp)
{
    return mStr.indexOf(regExp) >= 0;
}


QString Parser::tillChar(const QChar ch)
{
    PARSER_CHECK_INDEX(QString());
    int start = mIndex;
    mIndex = mStr.indexOf(ch, mIndex);
    PARSER_CHECK_LENGTH(QString());

    return mStr.mid(start, mIndex - start);
}

QString Parser::firstLine()
{
    PARSER_CHECK_INDEX(QString());

    int start = mIndex;
    while( mIndex < mLength ) {
        const QChar ch = mStr[mIndex];
        if( ch == '\r' || ch == '\n'  ) {
            break;
        }

        mIndex ++;
    }

    if( start != mIndex && mIndex >= mLength ) {
        return mStr.mid(start, mIndex - start);
    }

    PARSER_CHECK_LENGTH(QString());

    return mStr.mid(start, mIndex - start);
}


