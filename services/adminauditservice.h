#ifndef ADMINAUDITSERVICE_H
#define ADMINAUDITSERVICE_H

#include <QDate>
#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include "../repositories/userrepository.h"
#include "acessoauditoriaentry.h"
#include "authenticateduser.h"

struct AdminAuditCodebookRow
{
    QString section;
    QString code;
    QString label;
};

struct AdminAuditActivityLogEntry
{
    QString timestamp;
    QString sequence;
    QString sessionId;
    QString user;
    QString screen;
    QString component;
    QString action;
    QString details;
    QString code;
};

struct AdminAuditExportRequest
{
    enum class Format
    {
        Csv,
        Pdf,
        Xlsx
    };

    AuthenticatedUser currentUser;
    bool includeUsers = false;
    bool includeDatabaseAudit = false;
    bool includeActivityLog = false;
    QDate startDate;
    QDate endDate;
    Format format = Format::Csv;
};

class AdminAuditService : public QObject
{
    Q_OBJECT
public:
    explicit AdminAuditService(QObject *parent = nullptr);

    AcessoAuditoriaEntries loadDatabaseAudit(QString &errorMsg) const;
    QStringList availableActivityLogFiles() const;
    QString activityLogLabel(const QString &filePath) const;
    QList<AdminAuditActivityLogEntry> loadActivityLog(const QString &filePath, QString &errorMsg) const;
    QList<UserListEntry> loadUsers(QString &errorMsg) const;
    QList<AdminAuditCodebookRow> loadCodebook(QString &errorMsg) const;
    bool exportData(const AdminAuditExportRequest &request, QString &outputFilePath, QString &errorMsg) const;
    bool startExport(const AdminAuditExportRequest &request, QString &errorMsg);
    bool isExportRunning() const;

signals:
    void exportStarted();
    void exportFinished(const QString &outputFilePath);
    void exportFailed(const QString &errorMsg);

private:
    QPointer<QFutureWatcher<void>> m_exportWatcher;
};

#endif // ADMINAUDITSERVICE_H
