#ifndef USERACTIVITYLOGGER_H
#define USERACTIVITYLOGGER_H

#include <QFileInfo>
#include <QString>
#include <QStringList>

class UserActivityLogger
{
public:
    static void initialize(const QString &dataDirectoryPath);
    static void setCurrentUser(int userId, const QString &userName);
    static void clearCurrentUser();
    static QString dataDirectoryPath();
    static QString logFilePath();
    static QStringList availableLogFiles();
    static QString codebookFilePath();
    static QStringList readLogLines(QString &errorMsg);
    static QStringList readLogLines(const QString &filePath, QString &errorMsg);
    static QStringList readCodebookLines(QString &errorMsg);
    static QString fileLabel(const QString &filePath);

    static void logEvent(int screenCode,
                         int componentCode,
                         int actionCode,
                         const QString &details = QString());

private:
    static void ensureReady();
    static void ensureLogDirectory();
    static void ensureCodebookFile();
    static void ensureLegacyMigration();
    static void appendLogLine(const QString &line);
};

#endif // USERACTIVITYLOGGER_H
