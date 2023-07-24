#ifndef LOGGER_H
#define LOGGER_H

#include <QString>
#include <QTextStream>
#include <QVector>
#include <QMap>
#include <QMutex>
#include <QTimer>
#include <QFileInfo>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>

//#define SITE_DIR "site"
//#define SITE_FILE "site.comp"

#define COUNTER_CLIENT_SOCKET 1

#define LOG_ENTRY_DT_FORMAT "dd.MM.yy-HH:mm:ss"
#define LOG_ENTRY_BEGIN "#$!"


class QFile;
class QTextStream;

class Logger : public QObject
{
    Q_OBJECT

    int mTick = 0;
    void cuInternal(const QString& str, bool isPrint = false );
public:
    enum struct Color {

        FG_BLACK    = 30,
        FG_RED      = 31,
        FG_GREEN    = 32,
        FG_YELLOW   = 33,
        FG_BLUE     = 34,
        FG_MAGENTA  = 35,
        FG_CYAN     = 36,
        FG_WHITE    = 37,
        FG_DEFAULT  = 39,

        BG_BLACK    = 40,
        BG_RED      = 41,
        BG_GREEN    = 42,
        BG_YELLOW   = 43,
        BG_BLUE     = 44,
        BG_MAGENTA  = 45,
        BG_CYAN     = 46,
        BG_WHITE    = 47,
        BG_DEFAULT  = 49,

        FG_BLACK_BR    = 90,
        FG_RED_BR      = 91,
        FG_GREEN_BR    = 92,
        FG_YELLOW_BR   = 93,
        FG_BLUE_BR     = 94,
        FG_MAGENTA_BR  = 95,
        FG_CYAN_BR     = 96,
        FG_WHITE_BR    = 97,

        BG_BLACK_BR    = 100,
        BG_RED_BR      = 101,
        BG_GREEN_BR    = 102,
        BG_YELLOW_BR   = 103,
        BG_BLUE_BR     = 104,
        BG_MAGENTA_BR  = 105,
        BG_CYAN_BR     = 106,
        BG_WHITE_BR    = 107,

    };

    enum struct CuAttr {
        OFF = 0,
        USCORE = 4,
        BLINK = 5,
        REVERSE = 7,
        HIDDEN = 8
    };

    enum Type
    {
        NONE = 'N',
        DEBG = 'D',
        INFO = 'I',
        WARN = 'W',
        ERRO = 'E',
        ASSE = 'A',
        COMD = '>'
    };

    enum TypeFlag
    {
        FLAG_NONE = 0,
        FLAG_DEBG = 0x1,
        FLAG_INFO = 0x2,
        FLAG_WARN = 0x4,
        FLAG_ERRO = 0x8,
        FLAG_ASSE = 0x10,
        FLAG_COMD = 0x20,
        FLAG_ALL = 0x3F

    };

    static TypeFlag typeToFlag(Type t) {
        TypeFlag f;
        switch(t) {
        case Type::NONE : f = TypeFlag::FLAG_NONE; break;
        case Type::DEBG : f = TypeFlag::FLAG_DEBG; break;
        case Type::INFO : f = TypeFlag::FLAG_INFO; break;
        case Type::WARN : f = TypeFlag::FLAG_WARN; break;
        case Type::ERRO : f = TypeFlag::FLAG_ERRO; break;
        case Type::ASSE : f = TypeFlag::FLAG_ASSE; break;
        case Type::COMD : f = TypeFlag::FLAG_COMD; break;
        }

        return f;
    }

    struct Entry{
        QDateTime mDt;
        QString mMsg;
        Type mType = Type::NONE;
        int mVerb = -1;
        int mTick = -1;
        int mChannel = -1;

        bool isValid(){ return mTick != -1; }

        QJsonObject toJson() const {
            QJsonObject json;
            json["dt"] = mDt.toString(LOG_ENTRY_DT_FORMAT);
            json["msg"] = mMsg;
            json["type"] = QString( static_cast<char>(mType) );
            json["v"] = mVerb;
            json["t"] = mTick;
            json["ch"] = mChannel;
            return json;
        }

    };

    typedef QList<Entry> Entries;

    QVector<Entry> mEntries;
    void appendToFile(const QString &str, Type type, int verbose, int channel = -1);

    bool mIsModern = true;

    QFile* mFile = nullptr;
    QString mFilePath;

    struct CounterDesc
    {
        int mCount = 0;
        QString mLastMsg;
    };

    typedef QMap<int, CounterDesc> CounterEntry;
    typedef QMap<int, CounterEntry> CounterType;
    CounterType mCounter;

    QMap<int, QString> mCounterNames;

    //
    int mVerbose = 0;

    bool mIsLastNewLine = false;
    int mPopupHeight = 0;

    QTextStream mStdout;
    QString mCuCmd;
    QJsonObject mHeader;
    int mCuLine = 1;
    bool mIsShowHeader = false;
    bool printHeader();
    Color mHeaderColor = Color::BG_GREEN_BR;

    QMutex mMutex;

    QTimer mTimerUpdate;

public:

    // Fucked up VT102 standart
    void cuClear();
    void cuAttr(CuAttr attr = CuAttr::OFF);
    void cuColor( Color fg = Color::FG_DEFAULT, Color bg = Color::BG_DEFAULT );
    void cuPosX(int column);
    void cuPos(int line, int column);
    void cuErase();
    void cuPrint(const QString& str);
    void cuPrintHex(int val);
    void cuUp( int lines);
    void cuDown( int lines);
    void cuLeft( int cols);
    void cuRight( int cols);
    void cuSave();
    void cuLoad();
    void cuFontBold();
    void cuFontItalic();
    void cuFontUnderline();
    void cuFontBlink();
    void cuFontReset();
    void cuRegion(int top, int bottom);

    void setLinePos(int pos);

    void popup(const QString& txt, QString title = QString() );
    void popupClean(int offset = 0);

public:

	Logger();
    ~Logger();

    void init();

    void cleanLogs();

    void enableModern(bool is = true){ mIsModern = is; }

    void print(const QString& txt,
               Logger::Color fg = Color::FG_DEFAULT,
               Logger::Color bg = Color::BG_DEFAULT,
               bool isNewLine = true);

    void printVerbosed(int verbose, int registrantId, int msgId,
                       const QString& txt,
                       Logger::Color fg = Color::FG_DEFAULT,
                       Logger::Color bk = Color::BG_DEFAULT);

    void setVerbose(int verbose);
    int verboseLevel(){ return mVerbose;}
    bool canVerbose(int verbose){ return verbose <= mVerbose; }

    bool error(int verbose, const QString& txt, int registrantId = -1, int msgId = -1);
    void warning(int verbose, const QString& txt, int registrantId = -1, int msgId = -1);
    void info(int verbose, const QString& txt, int registrantId = -1, int msgId = -1);
    void debug(int verbose, const QString& txt);
    void answer(const QString& txt);
    void cmd(const QString& txt);

    void counterRegister(int id, const QString &name);
    bool counterHasRegistration(int id);
    bool counterHit(int id, int msgId, const QString &msg);
    QString counterPrintAll();
    QString counterPrintKey(int key);

    void setHeader(const QJsonObject &header);
    void showHeader(bool is);
    bool isHeader(){ return mIsShowHeader; }
    bool isModern(){ return mIsModern; }
    void setHeaderColor( Color col){ mHeaderColor = col; }

    void flush();

    QList<QFileInfo> getFiles(const QDateTime &after = QDateTime(), const QDateTime &before = QDateTime());
    QDateTime getStart();


    Entries get(const QDateTime &after, const QDateTime &before, const int channel = -1);
    QJsonArray getJson(const QDateTime &after, const QDateTime &before, const int channel = -1);
    QJsonArray getJson(int& tick, const int verbose, const int channel = -1);

    QString makeColorString(Logger::Color fg, Color bg = Color::BG_DEFAULT);

    QString filePath(){ return mFilePath; }
    QFile* file(){ return mFile; }


private slots:
    void onUpdate();
};


extern Logger gLog;

#define DBG1(__msg__, __arg1__) gLog.debug(0, QString(__msg__ " %2:%3").arg(__arg1__).arg(__FILE__).arg(__LINE__) )
#define DBG2(__msg__, __arg1__, __arg2__) gLog.debug(0, QString(__msg__ " %3:%4").arg(__arg1__).arg(__arg2__).arg(__FILE__).arg(__LINE__) )


#endif // LOGGER_H
