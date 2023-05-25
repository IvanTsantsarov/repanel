#include "game_cowsbulls.h"



void GameCowsBulls::onStart()
{
    printInfo("** Bulls and Cows **.\n How many digits should be the number? Enter a value between 3 and 9:" );
}

bool GameCowsBulls::onMove(const QString &txt)
{
    if( !mDigitsCount ) {

        bool isOk = false;
        mDigitsCount = txt.toInt(&isOk);
        if( !isOk ) {
            printError("Wrong number. Enter again a number between 3 and 9:");
            return true;
        }

        if( mDigitsCount > 9 ){
            printError("Number too long. Enter again a number between 3 and 9:");
            return true;
        }

        for( int i = 0; i < mDigitsCount; i ++) {
            mNumber.append( QChar(48 + randInt(1, 9)) );
        }

        printInfo(STR1("Number with %1 digits generated. Now gues it!", mDigitsCount) );
        return true;
    }

    if( txt.length() != mDigitsCount ) {
        printError(STR1("Number must be with %1 digits !", mDigitsCount) );
        return true;
    }

    int bulls = 0;
    int cows = 0;
    for( int i = 0; i < mDigitsCount; i ++) {
        QChar ch = txt[i];
        if( ch == mNumber[i] ) {
            bulls ++;
        } else {
            for( int j = 0; j < mDigitsCount; j ++ ) {
                if( i == j ) {
                    continue;
                }

                if( ch == mNumber[j] ) {
                    cows ++;
                }
            }
        }
    }

    if( bulls == mDigitsCount ) {
        printSuccess("CORRECT! Game Over!");
        return false;
    }

    printInfo(STR2("%1 Bulls, %2 Cows", bulls, cows) );

    return true;
}
