#ifndef GAME_COWSBULLS_H
#define GAME_COWSBULLS_H

#include "game.h"

class GameCowsBulls : public Game
{
    QString mNumber;
    int mDigitsCount = 0;
public:
    GameCowsBulls() { }
    GameCowsBulls( const GameCowsBulls& ) : Game (*this) { }

    void onStart();
    bool onMove(const QString& txt);
};

Q_DECLARE_METATYPE(GameCowsBulls)

#endif // GAME_COWSBULLS_H
