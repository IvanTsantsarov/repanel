#include "game.h"
#include "game_cowsbulls.h"
#include "../logger.h"
#include "../tools.h"

QList<Game::Desc> Game::mGames;


void Game::gamesRegister(const QByteArray &className, const QString &name, const QString &rules)
{
    Desc desc;
    desc.mClassId = QMetaType::type(className);

    Q_ASSERT(desc.mClassId != QMetaType::UnknownType);

    desc.mName = name;
    desc.mRules = rules;
    mGames.append(desc);
}



void Game::gamesInfo()
{
    gLog.print( STR1("Found %1 games", mGames.count()) );
    foreach( Game::Desc desc, mGames) {
        gLog.answer("===========================================");
        gLog.answer(desc.mName);
        gLog.print(desc.mRules);
        gLog.answer("===========================================");
    }
}

Game *Game::gamesRun(int index)
{
    if( index < 0 || index > mGames.count() ) {
        gLog.error( 0, STR1("No game with index %1", index) );
        return nullptr;
    }

    Desc desc = mGames.at(index);
    Game* gamePtr = reinterpret_cast<Game*>( QMetaType::create(desc.mClassId) );

    if( gamePtr ) {
        gLog.info(0, STR1("Game \"%1\" stated!", desc.mName));
        gamePtr->onStart();
    }else {
        gLog.error(0, STR1("Error starting game:\"%1\"", desc.mName));
    }


    return gamePtr;
}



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

/*
Game::Game()
{
    gLog.answer( STR1("* Game %1 started. Use \"exit\" or \"pause\" command while playing.\n", mName) );
}
*/
bool Game::update(const QString &txt)
{
    QString txtLow = txt.toLower();

    if( "exit" == txtLow || "quit" == txtLow ) {
        onFinish();
        gLog.answer( STR1("* Game %1 finished", mName) );
        return false;
    }

    if( "pause" == txtLow ) {
        mIsPaused = true;
        gLog.answer( STR1("* Game %1 PAUSED. Type \"game resume\" to continue playing...\n", mName) );
        return true;
    }

    return onMove(txtLow);
}

int Game::randInt(int min, int max)
{
    return min + qrand() % (max - min + 1);
}
