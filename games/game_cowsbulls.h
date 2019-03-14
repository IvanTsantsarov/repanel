#ifndef GAME_COWSBULLS_H
#define GAME_COWSBULLS_H

#include "game.h"

class GameCowsBulls : public Game
{
    QString mNumber;
    int mDigitsCount = 0;
public:
    GameCowsBulls();
    void start();
    void onPlayer(const QString& txt);
    void finish();
};

#endif // GAME_COWSBULLS_H
