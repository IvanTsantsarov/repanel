#ifndef LOGGER_H
#define LOGGER_H

#include <QString>

class QFile;

class Logger
{
    enum Type
        {
            NONE = 0,
            DEBG = 1,
            INFO = 2,
            WARN = 3,
            ERRO = 4,
            ASSE = 5,
            CTRL = 6
        };

    void appendToFile(const QString &str, Type type);
    QFile* mStdOut = nullptr;
public:


	Logger();
    ~Logger();
    bool error(const QString& txt);
    void warning(const QString& txt);
    void info(const QString& txt);
    void debug(const QString& txt);
    void ctrl(const QString& txt);

	unsigned int msec();
    unsigned int msecReal();
    QFile* mFile = nullptr;

    QString updateCommands();
};

extern Logger gLog;

#endif // LOGGER_H
