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
    void printStart(const QString& msg);
    void printError(const QString& msg);
    void printInfo(const QString& msg);
    void printSuccess(const QString& msg);

public:
    explicit Game(const QString& _name, QObject *parent = nullptr);
    bool isPaused(){ return mIsPaused; }
    void pause(bool is){ mIsPaused = is; }
    int randInt(int min, int max);

    virtual void start() = 0;
    virtual void onPlayer(const QString& txt) = 0;
    virtual void finish() = 0;


signals:

public slots:
};

#endif // GAME_H
