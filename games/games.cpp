#include "game.h"
#include "game_cowsbulls.h"

// Add here newly registered games

void Game::gamesInit()
{
    GameRegister( GameCowsBulls, "Bulls and Cows",
                "Guess a randomly generated number."
                "After each try will be returned the count"
                "of Cow and/or Bull digits. Bull digit means that it persists"
                "in the number at the same place. Cow digit means that number persists"
                "but it's not in the same place." );
}
