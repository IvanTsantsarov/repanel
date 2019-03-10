#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <iostream>

#include "logger.h"
#include "macros.h"
#include "settings.h"

#define LOG_DIR "log"
#define LOG_EXT "txt"
#define CU_ESC "\033"
#define CU_CMD CU_ESC "["

#define LOG_UPDATE_TIMEOUT 200

Logger gLog;

void Logger::appendToFile(const QString &str, Type type )
{
    if( !mFile || !mFile->isOpen() )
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
    case COMD: typeStr = ">:"; break;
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
    debug(0, STR1("Current dir is:%1", dir.absolutePath()) );

    if( !dir.exists(LOG_DIR))
        dir.mkdir(LOG_DIR);

    QString fileName = QString("%1/%2.%3")
            .arg(LOG_DIR)
            .arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_HH_mm_ss"))
            .arg(LOG_EXT);

    mFile = new QFile(fileName);
    if( !mFile->open(QIODevice::WriteOnly))
        qDebug() << "Error opening log file:" << fileName;
}

Logger::~Logger()
{
    mFile->close();

    QString msg = counterPrintAll();

    if( !msg.isEmpty() ) {
        print("Messages counter:");
        print("~~~~~~~~~~~~~~~~~");
        print( msg );
    }
}

void Logger::init()
{
    // gPanelConfig not available here, because Logger is first to initialize
    QSettings s(PANEL_CONFIG_NAME, QSettings::IniFormat );
    mIsModern = s.value("isModernTerminal").toBool();

    connect( &mTimerUpdate, SIGNAL(timeout()), this, SLOT(onUpdate()) );
    mTimerUpdate.start(LOG_UPDATE_TIMEOUT);
}

void Logger::cleanLogs()
{
    QString logPath = STR2("%1/%2", QDir::current().absolutePath(), LOG_DIR);
    QDir dir( logPath );

    // delete old logs
    QDateTime dt = QDateTime::currentDateTime();
    qint64 days = gPanelConfig.Int("logFilesLifeTime");
    dt = dt.addDays(-days);

    QStringList filters;
    filters << "*." LOG_EXT;
    QStringList files = dir.entryList(filters);

    foreach(QString fileName, files) {
        QString path = STR2("%1/%2", LOG_DIR, fileName);
        QFileInfo fi(path);

#if QT_OLD_VERSION
        if( fi.created() < dt ) {
#else
        if( fi.birthTime() < dt ){
#endif
            QFile f(path);
            f.remove();
        }
    }
}

void Logger::print(const QString& txt, Logger::Color fg, Logger::Color bg, bool isNewLine)
{
    if( !mIsModern ) {
        std::cout << txt.toUtf8().data() << "\n";
        return;
    }

    cuPos(mCuLine, 1);
    cuColor(fg, bg);
    if( !mIsLastNewLine && isNewLine ) cuPrint("\n\r");
    cuPrint(txt);
    if( isNewLine ) cuPrint("\n\r");

    printHeader();

    mCuLine += txt.count('\n');
    mIsLastNewLine = isNewLine;
}

void Logger::printHeader()
{
    if( !mIsShowHeader) {
        return;
    }

    cuSave();
    cuPos( 1, 1 );
    cuErase();
    cuColor(Color::FG_BLACK, Color::BG_GREEN_BR);
    cuPrint(mHeader);
    cuColor();
    cuLoad();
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
    if( canVerbose(verbose) ) {
        print(txt, Color::FG_BLACK_BR);
    }
}

void Logger::answer(const QString &txt)
{
    print(txt, Color::FG_BLUE_BR);
}

void Logger::cmd(const QString &txt)
{
    appendToFile(txt, Type::COMD);
    print( QString(">%1").arg(txt), Color::FG_CYAN);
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
        return QString();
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

void Logger::setHeader(const QString &header)
{
    mHeader = header;
    printHeader();
}

void Logger::showHeader(bool is)
{
    mIsShowHeader = is;

    if( !mIsModern ) {
        gLog.answer(mHeader);
    }
}

void Logger::flush()
{
    onUpdate();
}


void Logger::setVerbose(int verbose)
{
    mVerbose = verbose;
    gLog.print( QString("Verbose level:%1").arg(verbose), Color::FG_MAGENTA_BR );
}


//////////////////////////////////////////////////////////////////////////////////////////
/// Cursor commands
//////////////////////////////////////////////////////////////////////////////////////////

void Logger::cuInternal(const QString& str, bool isPrint)
{
    if( !mIsModern ) return;

    QMutexLocker locker(&mMutex);

    if( isPrint ) {
        QTextStream(stdout) << mCuCmd;
        mCuCmd.clear();
    } else  {
        mCuCmd.append(str);
    }
}

void Logger::cuClear()
{
    for( int i = 0; i < 100; i ++ )
        qDebug() << "\n";
}

void Logger::cuAttr(Logger::CuAttr attr)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1m").arg(static_cast<int>(attr)) );

}


void Logger::cuColor(Logger::Color fg, Logger::Color bg )
{
    if( !mIsModern ) return;

        cuInternal( QString(CU_CMD "%1;%2m")
                       .arg(static_cast<int>(fg))
                       .arg(static_cast<int>(bg)) );

}

void Logger::cuPos(int line, int column)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1;%2H").arg(line).arg(column) );
}

void Logger::cuErase()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "K" );
}

void Logger::cuPrint(const QString &str)
{
    if( !mIsModern ) return;
    cuInternal(str);
}

void Logger::cuUp(int lines)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1A").arg(lines) );
}

void Logger::cuDown(int lines)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1B").arg(lines) );
}

void Logger::cuLeft(int cols)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1D").arg(cols) );
}

void Logger::cuRight(int cols)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1C").arg(cols) );
}

void Logger::cuSave()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "s" );
}

void Logger::cuLoad()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "u" );
}

void Logger::cuRegion(int top, int bottom)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1;%2r").arg(top).arg(bottom) );
}

void Logger::onUpdate()
{
    if( !mIsModern ) return;
    cuInternal( "", true );
}



