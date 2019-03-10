#ifndef OS_H
#define OS_H

#include <QString>
#include <QTimer>

class QProcess;

class OS : public QObject
{
    Q_OBJECT


    QString mSuPass;
    QTimer mTimer;

public:

	OS();

	void init();
	void setSuPassword(const QString& pass){ mSuPass = pass; }
    bool runShellCmd(QString cmd, bool isRoot = false, QString* out = nullptr, int* exitCode = nullptr , bool isAsync = false);
    QProcess *runProcess(QString cmd, bool isDetached);

    void chmod(QString path, QString mode, bool isRoot = false);
	bool shuthdown();
	bool restart();

    void restartApp();

    [[noreturn]]
    static void startAppBackground();

    static bool fileExists(const QString& filePath);

    QString rootPassword(){ return mSuPass; }

    static long memAll();
    static long memFree();

};

extern OS gOS;

#endif // OS_H
