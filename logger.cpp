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

    print("Messages counter:");
    print("~~~~~~~~~~~~~~~~~");
    print( counterPrintAll() );
}

void Logger::print(const QString& txt, Logger::Color fg, Logger::Color bk, bool isNewLine)
{

    // 033 is in octal!!!
    QString colorString = QString("%1\033[%2;%3m")
            .arg(!mIsLastNewLine && isNewLine ? "\n" : "")
            .arg(INT(fg))
            .arg(INT(bk));

    QString all = mIsColor ? QString("%1%2%3\033[%4m")
                             .arg(colorString).arg(txt)
                             .arg(isNewLine ? "\n" : "")
                             .arg(INT(Color::FG_DEFAULT))
                           :
                             QString("%1%2").arg(txt).arg(isNewLine ? "\n" : "");

    mIsLastNewLine = isNewLine;
    QTextStream(stdout) << all;
}

void Logger::printVerbosed(int verbose, int registrantId, int msgId,
                           const QString& txt, Logger::Color fg, Logger::Color bk)
{
    if( canVerbose(verbose) ) {
        if( counterHit(registrantId, msgId, txt) ) {
            print(QString(",%1 %2").arg(registrantId).arg(msgId), fg, bk, false);
        } else {
            print(txt, fg, bk, true);
        }
    }
}


bool Logger::error(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::ERRO);
    printVerbosed(verbose, registrantId, msgId, txt, Color::FG_RED_BR, Color::BG_DEFAULT );
    return false;
}

void Logger::warning(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::WARN);
    printVerbosed(verbose, registrantId, msgId, txt, Color::FG_YELLOW, Color::BG_DEFAULT );
}

void Logger::info(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::INFO);
    printVerbosed(verbose, registrantId, msgId, txt, Color::FG_GREEN, Color::BG_DEFAULT );
}

void Logger::debug(int verbose, const QString &txt)
{
    appendToFile(txt, Type::DEBG);

    if( canVerbose(verbose) ) {
        print(txt, Color::FG_MAGENTA);
    }
}

void Logger::ctrl(int verbose, const QString &txt)
{
    appendToFile(txt, Type::CTRL);

    if( canVerbose(verbose) ) {
        print(txt, Color::FG_CYAN);
    }
}

void Logger::counterRegister(int id, const QString& name)
{
    if( !counterHasRegistration(id) ) {
        CounterEntry map;
        mCounter[id] = map;
        mCounterNames[id] = name;
    }
}

bool Logger::counterHasRegistration(int id)
{
    return mCounter.find(id) != mCounter.end();
}

bool Logger::counterHit(int id, int msgId, const QString& msg)
{
    if( id < 0 ) {
        // not verbosed msg
        return false;
    }

    Q_ASSERT(counterHasRegistration(id));
    CounterDesc& desc = mCounter[id][msgId];
    desc.mCount ++;
    desc.mLastMsg = msg;
    return desc.mCount > 1;
}

QString Logger::counterPrintAll()
{
    QString result;
    QTextStream ts(&result);

    QList<int> keys = mCounter.keys();

    if( !keys.count() ) {
        ts << "  No registrants/messages.";
    } else {
        foreach( int key, keys ) {
            ts << mCounterNames[key] << "=>\n"
               << counterPrintKey(key);
        }
    }

    return result;
}

QString Logger::counterPrintKey(int key)
{
    QString result;
    QTextStream ts(&result);

    CounterEntry& entry = mCounter[key];
    QList<int> keys = entry.keys();
    if( !keys.count() ) {
        ts << "  No messages.";
    } else {
        foreach( int key, keys ) {
            CounterDesc& desc = entry[key];
            ts << "  " << desc.mCount << " (" << key << ") : "<< "\"" << desc.mLastMsg << "\"\n";
        }
    }

    return result;
}


void Logger::setVerbose(int verbose)
{
    mVerbose = verbose;
    gLog.print( QString("Verbose level:%1").arg(verbose), Color::FG_MAGENTA_BR );
}
