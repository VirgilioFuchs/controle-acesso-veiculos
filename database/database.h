#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

class database
{
public:
    explicit database(const QString &path);
    bool isOpenDatabase() const;

    bool isNewDatabase() const;
    bool createTable();

private:
    void applyPerformancePragmas();
    bool ensureAcessosColumns();
    bool ensureAcessosIndexes();
    bool ensureAcessosFts();
    bool ensureUniqueUserLogins();
    bool ensureVeiculosColumns();
    void optimizeDatabase();

    QSqlDatabase m_db;
    bool m_isNew = false;
};

#endif // DATABASE_H
