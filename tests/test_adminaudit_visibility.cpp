#include <QCoreApplication>
#include <QDir>
#include <QFile>

#include <iostream>

static QString readProjectFile(const QString &relativePath)
{
    QDir sourceRoot(QCoreApplication::applicationDirPath());
    sourceRoot.cdUp();
    sourceRoot.cdUp();

    QFile file(sourceRoot.filePath(relativePath));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    return QString::fromUtf8(file.readAll());
}

static bool check(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    bool ok = true;

    const QString widgetSource = readProjectFile(QStringLiteral("ui/admin/adminauditwidget.cpp"));
    const QString widgetHeader = readProjectFile(QStringLiteral("ui/admin/adminauditwidget.h"));
    const QString serviceSource = readProjectFile(QStringLiteral("services/adminauditservice.cpp"));

    ok &= check(!widgetSource.isEmpty(), "missing adminauditwidget.cpp");
    ok &= check(!widgetHeader.isEmpty(), "missing adminauditwidget.h");
    ok &= check(!serviceSource.isEmpty(), "missing adminauditservice.cpp");

    ok &= check(widgetSource.contains("Entrada cadastrada por"),
                "audit panel should label creator column");
    ok &= check(widgetSource.contains("Saida/acao executada por"),
                "audit panel should label executor column");
    ok &= check(widgetSource.contains("entry.adicionadoPor"),
                "audit panel should surface creator data");
    ok &= check(widgetSource.contains("entry.ator"),
                "audit panel should surface executor data");
    ok &= check(serviceSource.contains("Entrada cadastrada por"),
                "service export should preserve creator label");
    ok &= check(serviceSource.contains("Saida/acao executada por"),
                "service export should preserve executor label");
    ok &= check(serviceSource.contains("entry.adicionadoPor"),
                "service export should keep creator data");
    ok &= check(serviceSource.contains("entry.ator"),
                "service export should keep executor data");

    ok &= check(widgetHeader.contains("std::shared_ptr<AdminAuditService>"),
                "admin audit widget should depend on service seam");
    ok &= check(widgetHeader.contains("std::shared_ptr<AdminUsersService>"),
                "admin audit widget should depend on admin users service seam");
    ok &= check(widgetSource.contains("m_auditService->loadDatabaseAudit"),
                "admin audit widget should read data through service");
    ok &= check(widgetSource.contains("m_adminUsersService->loadUsers"),
                "admin audit widget should load users through service");
    ok &= check(widgetSource.contains("m_auditService->startExport"),
                "admin audit widget should export through service");
    ok &= check(!widgetSource.contains("AcessosRepository::"),
                "admin audit widget should not talk to repository directly");
    ok &= check(!widgetSource.contains("UserRepository::"),
                "admin audit widget should not talk to user repository directly");

    return ok ? 0 : 1;
}
