#include "game_cowsbulls.h"



GameCowsBulls::GameCowsBulls() : Game("Cows and Bulls")
{

}

void GameCowsBulls::start()
{

}

void GameCowsBulls::onPlayer(const QString &txt)
{
    if( !mDigitsCount ) {

        bool isOk = false;
        mDigitsCount = txt.toInt(&isOk);
        if( !isOk ) {
            printError("Wrong number. Enter again a number between 3 and 9:");
            return;
        }

        if( mDigitsCount > 9 ){
            printError("Number too long. Enter again a number between 3 and 9:");
            return;
        }

        for( int i = 0; i < mDigitsCount; i ++) {
            mNumber.append(30 + randInt(1, 9));
        }

        printInfo(STR1("Number with %1 digits generated. Now gues it!", mDigitsCount) );
        return;
    }

}

void GameCowsBulls::finish()
{

}
