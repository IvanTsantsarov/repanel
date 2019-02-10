#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>

#include "logger.h"
#include "macros.h"

#define LOG_DIR "log"

Logger gLog;

void Logger::appendToFile(const QString &str, Type type )
{
    if( !mFile->isOpen() )
        return;

    QString typeStr;
    switch(type)
    {
    case NONE: typeStr = "N:"; break;
    case INFO: typeStr = "I:"; break;
    case WARN: typeStr = "W:"; break;
    case ERRO: typeStr = "E:"; break;
    case ASSE: typeStr = "A:"; break;
    case DEBG: typeStr = "D:"; break;
    case CTRL: typeStr = ">:"; break;
    }

    QString head = QString("[%1]").arg(QDateTime::currentDateTime().toString("HH:mm:ss"));

    QString all = QString("%1%2%3").arg(head).arg(typeStr).arg(str);

    all.append("\n");
    if( !mFile->write(all.toUtf8()) )
        qDebug() << "*** Error writing into log file:" << mFile->fileName();
    else
        mFile->flush();
}

Logger::Logger()
{
    QDir dir(QDir::current());
    if( !dir.exists(LOG_DIR))
        dir.mkdir(LOG_DIR);

    QString fileName = QString("%1/%2.txt").arg(LOG_DIR).arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_HH_mm_ss"));
    mFile = new QFile(fileName);
    if( !mFile->open(QIODevice::WriteOnly))
        qDebug() << "Error opening log file:" << fileName;
}

Logger::~Logger()
{
    mFile->close();
}

void Logger::print(const QString& txt, Logger::Color fg, Logger::Color bk)
{
    // 033 is in octal!!!
    QString colorString = QString("\033[%1;%2m").arg(INT(fg)).arg(INT(bk));
    QString all = mIsColor ? QString("%1%2\n\033[%3m").arg(colorString).arg(txt).arg(INT(Color::FG_DEFAULT)) : txt;
    QTextStream(stdout) << all;
}


bool Logger::error(const QString& txt, int countId, int msgId)
{
    appendToFile(txt, Type::ERRO);

    if( (countId >= 0) && !reg(countId, countId) ) {
        print(txt, Color::FG_RED);
    }

    return false;
}

void Logger::warning(const QString& txt)
{
    appendToFile(txt, Type::WARN);
    print(txt, Color::FG_YELLOW);
}

void Logger::info(const QString& txt)
{
    appendToFile(txt, Type::INFO);
    print(txt, Color::FG_GREEN);
}

void Logger::debug(const QString &txt)
{
    appendToFile(txt, Type::DEBG);
    print(txt, Color::FG_MAGENTA);
}

void Logger::ctrl(const QString &txt)
{
    appendToFile(txt, Type::CTRL);
    print(txt, Color::FG_CYAN);
}

void Logger::registerCounter(int id)
{
    if( !isRegistered(id) ) {
        QMap<int, int> map;
        mCounter[id] = map;
    }
}

bool Logger::isRegistered(int id)
{
    return mCounter.find(id) != mCounter.end();
}

bool Logger::reg(int id, int msgId)
{
    Q_ASSERT(isRegistered(id));
    mCounter[id][msgId] ++;
    return mCounter[id][msgId] > 1;
}



