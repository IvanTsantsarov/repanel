#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>

#include "logger.h"
#include "macros.h"

#define LOG_DIR "log"

Logger gLog;

void Logger::appendToFile(const QString &str, Type type)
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
    case CTRL: typeStr = "C:"; break;
    }

    QString head = QString("[%1]").arg(QDateTime::currentDateTime().toString("HH:mm:ss"));

    QString all = QString("%1%2%3").arg(head).arg(typeStr).arg(str);
    qDebug() << all;
    all.append("\n");
    if( !mFile->write(all.toUtf8()) )
        qDebug() << "*** Error writing into log file:" << mFile->fileName();
    else
        mFile->flush();
}

Logger::Logger()
{
    unsigned int seed = UINT(QTime::currentTime().msec());
    qDebug() << "Seed is:" << seed;
    srand( seed );

    QDir dir(QDir::current());
    if( !dir.exists(LOG_DIR))
        dir.mkdir(LOG_DIR);

    QString fileName = QString("%1/%2.txt").arg(LOG_DIR).arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_HH_mm_ss"));
    mFile = new QFile(fileName);
    if( !mFile->open(QIODevice::WriteOnly))
        qDebug() << "Error opening log file:" << fileName;

    mStdOut = new QFile;
    mStdOut->open(stdout, QIODevice::ReadOnly);
}

Logger::~Logger()
{
    mFile->close();
}

bool Logger::error(const QString& txt)
{
    appendToFile(txt, Type::ERRO);
	return false;
}

void Logger::warning(const QString& txt)
{
    appendToFile(txt, Type::WARN);
}

void Logger::info(const QString& txt)
{
    appendToFile(txt, Type::INFO);
}

void Logger::debug(const QString &txt)
{
    appendToFile(txt, Type::DEBG);
}

void Logger::ctrl(const QString &txt)
{
    appendToFile(txt, Type::CTRL);
}

QString Logger::updateCommands()
{
   QByteArray ba = mStdOut->readAll();
   ba.replace('\n', '\0');
   return QString::fromUtf8( ba );
}
