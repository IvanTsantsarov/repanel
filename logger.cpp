#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <iostream>

// #include <ncurses.h> // some day...

#include "logger.h"
#include "tools.h"
#include "macros.h"
#include "settings.h"
#include "version.h"
#include "exit_codes.h"

#define LOG_DIR "log"
#define LOG_EXT "txt"
#define CU_ESC "\033"
#define CU_CMD CU_ESC "["

#define LOG_UPDATE_TIMEOUT 200
#define LOG_ENTRIES_MAX_COUNT 100
#define LOG_PRINT_BUFFER_SIZE (4*1024)

#define LOG_WIDTH 80
#define LOG_POPUP_WIDTH 80

Logger gLog;

void Logger::appendToFile(const QString &str, Type type, int verbose, int channel )
{
    if( !mFile || !mFile->isOpen() )
        return;

    QString typeStr = QString("%1:").arg(QChar::fromLatin1(type));

    QDateTime dt = QDateTime::currentDateTime();
    QString head = QString("[%1,%2]")
            .arg(dt.toString(LOG_ENTRY_DT_FORMAT))
            .arg(verbose);

    QString all = QString("%1%2%3").arg(head).arg(typeStr).arg(str);

    Entry entry;
    entry.mTick = mTick ++;
    entry.mMsg = str;
    entry.mDt = dt;
    entry.mType = type;
    entry.mVerb = verbose;
    entry.mChannel = channel;
    mEntries.append(entry);

    if( mEntries.count() > LOG_ENTRIES_MAX_COUNT) {
        mEntries.removeFirst();
    }

    all.append("\n");
    if( !mFile->write(all.toUtf8()) )
        qDebug() << "*** Error writing into log file:" << mFile->fileName();
    else
        mFile->flush();
}



Logger::Logger() :
    mStdout(stdout)
{
    QDir dir(QDir::current());
    debug(0, STR1("Current dir is:%1", dir.absolutePath()) );

    if( !dir.exists(LOG_DIR))
        dir.mkdir(LOG_DIR);

    mFilePath = QString("%1/%2.%3")
            .arg(LOG_DIR)
            .arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_HH_mm_ss"))
            .arg(LOG_EXT);


    mCuCmd.reserve(LOG_PRINT_BUFFER_SIZE);

    mFile = new QFile(mFilePath);
    if( !mFile->open(QIODevice::ReadWrite | QIODevice::Text)) {
        qDebug() << "*** Error opening log file:" << mFilePath;
        exit(EXIT_CODE_ERROR_LOG);
    }
}

Logger::~Logger()
{
    mFile->close();
    mFile->deleteLater();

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

QList<QFileInfo> Logger::getFiles(const QDateTime& after, const QDateTime& before)
{
    QList<QFileInfo> list;

    QString logPath = STR2("%1/%2", QDir::current().absolutePath(), LOG_DIR);
    QDir dir( logPath );

    QStringList filters;
    filters << "*." LOG_EXT;
    QStringList files = dir.entryList(filters, QDir::Files | QDir::NoDotAndDotDot, QDir::Time);

    foreach(QString fileName, files) {
        QString path = STR2("%1/%2", LOG_DIR, fileName);
        QFileInfo fi(path);
        QDateTime dtc = fi.birthTime();
        QDateTime dtm = fi.lastRead();

        bool isAppend = true;

        if( !before.isNull() ) {
            if( dtc > before ) {
                isAppend = false;
            }
        }

        if( !after.isNull() ) {
            if( dtm < after ) {
                isAppend = false;
            }
        }

        if( isAppend ) {
            list.append(fi);
        }
    }

    return list;
}

QDateTime Logger::getStart()
{
    QList<QFileInfo> list = getFiles();
    QDateTime dt = QDateTime::currentDateTime();
    foreach(QFileInfo fi, list) {
        if( dt < fi.birthTime() ) {
            dt = fi.birthTime();
        }
    }

    return dt;
}

Logger::Entries Logger::get(const QDateTime &after, const QDateTime &before, const int channel )
{
    QString chunk;
    QList<QFileInfo> list = getFiles(before, after);
    foreach(QFileInfo fi, list) {
        chunk += Tools::fileReadAll(fi.filePath());
    }

    QString entries;
    int start = 0;
    int end = chunk.indexOf(LOG_ENTRY_BEGIN);
    while( end >= 0 ) {
        entries.append( chunk.mid(start, end));
        start = end + 1;
        end = chunk.indexOf(LOG_ENTRY_BEGIN, start);
    }
    entries.append(chunk.mid(start, end));


    Entries result;
    foreach( QString str, entries ) {

        Entry e;

        // parse date&time
        start = str.indexOf('[');
        if( start < 0 ) continue;

        end = str.indexOf(',', start);
        if( end < 0 ) continue;

        QString dtStr = str.mid(start, end - start);
        if( dtStr.isEmpty())  continue;

        e.mDt = QDateTime::fromString(LOG_ENTRY_DT_FORMAT);

        if( e.mDt < after && e.mDt > before ) {
            continue;
        }

        if( (-1 != channel) && (channel != e.mChannel) ) {
            continue;
        }

        // parse verbose
        start = end + 1;
        end = str.indexOf(']', start);
        QString verbStr = str.mid(start, end - start);
        e.mVerb = verbStr.toInt();

        // parse type
        start = end + 1;
        end = str.indexOf(':', start);
        if( end < 0 ) continue;

        QString typeStr = str.mid(start, end - start);
        if( typeStr.length() != 1) continue;
        *(reinterpret_cast<char*>(&e.mType)) = typeStr[0].toUpper().toLatin1();

        start = end + 1;
        e.mMsg = str.mid(start);

        result.append(e);
    }

    return result;
}

QJsonArray Logger::getJson(const QDateTime &after, const QDateTime &before, const int channel )
{
    Entries entries = get(after, before, channel);
    QJsonArray arr;
    foreach( Entry entry, entries) {
        arr.append(entry.toJson());
    }

    return arr;
}

QJsonArray Logger::getJson(int &tick, const int verbose, const int channel)
{

    // channel = -1;

    QJsonArray arr;

    foreach( const Entry& e, mEntries ) {
        if( verbose < e.mVerb || tick >= e.mTick ) {
            continue;
        }

        // TODO:must be a box in the log window to select for wich channel
        // to perform this commented check
        /*
        if( (-1 != channel) && (channel != e.mChannel) ) {
            continue;
        }
        */

        arr.append(e.toJson());
        tick = e.mTick;
    }


    return arr;
}

void Logger::cleanLogs()
{
    // delete old logs
    QDateTime dt = QDateTime::currentDateTime();
    qint64 days = gPanelConfig.Int("logFilesLifeTime");
    dt = dt.addDays(-days);

    QList<QFileInfo> list = getFiles(QDateTime(), dt);

    foreach(QFileInfo fi, list) {
        QFile f(fi.filePath());
        f.remove();
    }
}

void Logger::print(const QString& txt, Logger::Color fg, Logger::Color bg, bool isNewLine)
{
    if( !mIsModern ) {
        if( isNewLine ) {
            std::cout << txt.toUtf8().data() << "\n";
        }else {
            std::cout << txt.toUtf8().data();
        }
        return;
    }

/*
    if( mIsLastNewLine) {
        cuPos(mCuLine, 1);
    }
*/
    cuColor(fg, bg);
    cuPrint(txt);

    if( isNewLine ) {
        cuPrint("\n\r");
    }

    printHeader();

    mCuLine += txt.count('\n');

    mIsLastNewLine = isNewLine;

    cuColor(Color::FG_DEFAULT, Color::BG_DEFAULT);
}

bool Logger::printHeader()
{
    if( !mIsShowHeader) {
        return false;
    }

    cuSave();
    int posx = 1;
    cuPos( 1, posx );
    cuErase();
    cuColor(Color::FG_BLACK, mHeaderColor);

    QString tm = mHeader["tm"].toString();
    QString net = mHeader["net"].toString();
    QString cpu = mHeader["cpu"].toString();
    QString mem = mHeader["mem"].toString();

    QString all;
    all.reserve(256);

    auto addString = [=, &all](const QString& str, int bound) {
        int len = str.length();
        if( len < bound ) {
            all.append(QString(bound - len, QChar(' ')));
        }
        all.append(str);
    };

    addString(NAME_FC, 8);
    addString(tm, 10);
    addString(net, 20);
    addString("CPU:", 5);
    addString(cpu, 3);
    addString("MEM:", 5);
    addString(mem, 20);
    cuPrint(all);

    cuColor();
    cuLoad();

    return true;
}


void Logger::printVerbosed(int verbose, int registrantId, int msgId,
                           const QString& txt, Logger::Color fg, Logger::Color bk)
{
    if( canVerbose(verbose) ) {
        if( !counterHit(registrantId, msgId, txt) ) {
            print(txt, fg, bk, true);
        }
    }
}


bool Logger::error(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::ERRO, verbose);
    printVerbosed(verbose, registrantId, msgId, txt, Color::FG_RED_BR, Color::BG_DEFAULT );
    return false;
}

void Logger::warning(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::WARN, verbose);
    printVerbosed(verbose, registrantId, msgId, txt, Color::FG_YELLOW, Color::BG_DEFAULT );
}

void Logger::info(int verbose, const QString& txt, int registrantId, int msgId)
{
    appendToFile(txt, Type::INFO, verbose);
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
    appendToFile(txt, Type::COMD, 0);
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

void Logger::setHeader(const QJsonObject &header)
{
    mHeader = header;
    printHeader();
}

void Logger::showHeader(bool is)
{
    mIsShowHeader = is;

    if( !mIsModern ) {
        gLog.answer( QString("%1 %2 %3 %4")
                     .arg(mHeader["tm"].toString())
                     .arg(mHeader["net"].toString())
                     .arg(mHeader["cpu"].toString())
                     .arg(mHeader["mem"].toString()) );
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
        mStdout << mCuCmd;
        mStdout.flush();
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

QString Logger::makeColorString(Logger::Color fg, Logger::Color bg)
{
    return QString(CU_CMD "%1;%2m")
            .arg(static_cast<int>(fg))
            .arg(static_cast<int>(bg));
}

void Logger::cuColor(Logger::Color fg, Logger::Color bg )
{
    if( !mIsModern ) return;
    cuInternal( makeColorString(fg, bg ) );
}



void Logger::cuPos(int line, int column)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1;%2H").arg(line).arg(column) );
}

void Logger::cuPosX(int column)
{
    if( !mIsModern ) return;
    if( column <= 0 ) {
        column = 1;
    }
    cuInternal( QString(CU_CMD "%1G").arg(column) );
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

void Logger::cuPrintHex(int val)
{
    QString str;
    str.setNum(val, 16);
    cuPrint(str);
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

void Logger::cuFontBold()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "1m" );
}

void Logger::cuFontItalic()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "3m" );
}

void Logger::cuFontUnderline()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "4m" );
}

void Logger::cuFontBlink()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "6m" );
}

void Logger::cuFontReset()
{
    if( !mIsModern ) return;
    cuInternal( CU_CMD "0m" );
}


void Logger::cuRegion(int top, int bottom)
{
    if( !mIsModern ) return;
    cuInternal( QString(CU_CMD "%1;%2r").arg(top).arg(bottom) );
}

void Logger::setLinePos(int pos)
{
    cuPos(mCuLine, pos);
}

void Logger::popup(const QString &txt, QString title)
{
    popupClean();

    int lineSize = LOG_POPUP_WIDTH - 2;
    bool isTitle = !title.isEmpty();

    if( isTitle ) {
        if( title.length() > lineSize) {
            title = title.left(lineSize);
        }
    }

    QStringList words = txt.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    QStringList lines;

    QString line;
    foreach( QString word, words) {
        if( (line.length() + word.length() + 1) <= lineSize) {
            line += " " + word;
        }else{
            lines.append(line);
            line.clear();
            line.append( word );
        }
    }

    if( !line.isEmpty() ) {
        lines.append(line);
    }

    lineSize = 0;
    foreach(QString line, lines) {
        if( line.length() > lineSize ) {
            lineSize = line.length();
        }
    }

    cuSave();
    cuPosX( 1 );
    mPopupHeight = lines.count() + 2 + (isTitle ? 1 : 0);
    cuUp(mPopupHeight);

    QString borderH = Tools::multiply( u8"\u2500", lineSize );
    QString borderUp = QString("%1%2%3").arg(u8"\u250c").arg(borderH).arg(u8"\u2510");
    QString borderDown = QString("%1%2%3").arg(u8"\u2514").arg(borderH).arg(u8"\u2518");
    QString borderV = u8"\u2502";

    cuColor(Color::FG_YELLOW_BR);
    cuPrint(borderUp);
    cuDown(1);
    cuPosX(1);

    if( isTitle ) {
        cuErase();
        cuPrint(borderV);
        cuPrint(title);
        cuFontReset();
        cuPrint(Tools::multiply(" ",lineSize - title.length()));
        cuPrint(borderV);
        cuDown(1);
        cuPosX(1);
    }


    foreach( QString line, lines ) {
        cuErase();
        cuColor(Color::FG_YELLOW_BR);
        cuPrint(borderV);
        cuColor(Color::FG_WHITE_BR);
        cuPrint(line);
        cuPrint(Tools::multiply(" ",lineSize - line.length()));
        cuColor(Color::FG_YELLOW_BR);
        cuPrint(borderV);
        cuDown(1);
        cuPosX(1);
    }

    cuPrint(borderDown);

    cuColor();
    cuLoad();
}

void Logger::popupClean(int offset)
{
    if( !mPopupHeight ) {
        return;
    }

    cuSave();
    cuPosX(1);

    if( offset ) {
        cuUp(offset);
    }

    for( auto i = 0; i < mPopupHeight; i ++ ) {
        cuUp(1);
        cuErase();
    }
    cuLoad();

    mPopupHeight = 0;
}

void Logger::onUpdate()
{
    if( !mIsModern ) return;
    cuInternal( "", true );
}


