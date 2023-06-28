#ifndef CONSOLE_READER_H
#define CONSOLE_READER_H

#include <QThread>
#include <termios.h>

#define TERMINAL_BUFFER_SIZE 1024

class ConsoleReader : public QThread
{
    Q_OBJECT

public:
    typedef enum{
        Enter = 0,
        Backspace,
        Tab,
        Escape,
        Up,
        Down,
        Right,
        Left
    }Key;

private:

    QString mBuffer;

    bool mIsMustErase = false;
    bool mIsGoodbye = false;
    bool mIsWaitingInput = false;

    struct termios mOldSettings;
    struct termios mNewSettings;

    void init(bool isEcho);

    void reset() {
        tcsetattr(0, TCSANOW, &mOldSettings);
    }

    void backspace(int count = 1);

signals:
    void keyPressed(ConsoleReader::Key key);

public:

    ConsoleReader(bool isEcho);
    ~ConsoleReader() {
        reset();
    }

   void run();

   const QString& read();

   void clearLine();
   void replace(const QString& newLine);
   void place(const QString& str);
   void bye();
   char getChar();
};


extern ConsoleReader* gConsoleReaderPtr;

#endif  // CONSOLEREADER_H

