#include "game.h"
#include "../logger.h"
#include "../tools.h"


void Game::printStart(const QString &msg)
{

}

void Game::printError(const QString &msg)
{
    gLog.print(msg, Logger::Color::FG_RED);
}

void Game::printInfo(const QString &msg)
{
    gLog.print(msg, Logger::Color::FG_YELLOW);
}

void Game::printSuccess(const QString &msg)
{
    gLog.print(msg, Logger::Color::FG_YELLOW_BR);
}

Game::Game(const QString &_name, QObject *parent) :
    QObject(parent), mName(_name)
{

}

int Game::randInt(int min, int max)
{
    //Tools::rnd()
    return min + (max - min) * rand() / RAND_MAX;
}
