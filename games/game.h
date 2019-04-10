#ifndef GAME_H
#define GAME_H

#include <QObject>

#include "../macros.h"

class Game : public QObject
{
    Q_OBJECT

    bool mIsPaused = false;
    QString mName;

protected:
    // tools
    int randInt(int min, int max);
    void printStart(const QString& msg);
    void printError(const QString& msg);
    void printInfo(const QString& msg);
    void printSuccess(const QString& msg);

    // virtuals
    // return false and game will finish
    virtual void onStart() { }
    virtual bool onMove(const QString& ) { return false; }
    virtual void onFinish(){ }

    struct Desc {
        int mClassId;
        QString mName;
        QString mRules;
    };

    static QList<Desc> mGames;



public:
    explicit Game() { }
    Game(const Game& ) : QObject() { }
    bool isPaused(){ return mIsPaused; }
    void pause(bool is){ mIsPaused = is; }
    bool update(const QString& txt);

    static void gamesInit();
    static void gamesInfo();
    static int gamesCount(){ return mGames.count(); }
    static void gamesRegister(const QByteArray &className, const QString& name, const QString& rules );
    static Game* gamesRun(int index);

public slots:
};

#define GameRegister(__class__, __name__, __rules__) { qRegisterMetaType<__class__>(#__class__); Game::gamesRegister(#__class__, __name__, __rules__); }

#endif // GAME_H
