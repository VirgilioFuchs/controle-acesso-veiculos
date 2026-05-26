#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTime>
#include <QVariant>

#include <iostream>

#include "../database/database.h"
#include "../repositories/acessosrepository.h"

static bool check(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}

static bool execSql(const QString &sql, const QVariantList &binds = {})
{
    QSqlQuery query;
    query.prepare(sql);
    for (const QVariant &value : binds) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        std::cerr << query.lastError().text().toStdString() << '\n';
        return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    bool ok = true;

    QTemporaryDir tempDir;
    ok &= check(tempDir.isValid(), "temporary database directory should be valid");
    if (!tempDir.isValid()) {
        return 1;
    }

    const QString dbPath = QDir(tempDir.path()).filePath(QStringLiteral("phase35.sqlite"));
    database db(dbPath);
    ok &= check(db.isOpenDatabase(), "temporary database should open");
    if (!db.isOpenDatabase()) {
        return 1;
    }

    ok &= check(execSql(
                    QStringLiteral("INSERT INTO usuarios (usuario_id, usuario_nome, usuario_login, usuario_senha, perfil, is_active) VALUES (?, ?, ?, ?, ?, ?)"),
                    {1, QStringLiteral("Dono Acesso"), QStringLiteral("dono-acesso"), QStringLiteral("senha"), QStringLiteral("funcionario"), 1}),
                "should insert owner user");
    ok &= check(execSql(
                    QStringLiteral("INSERT INTO usuarios (usuario_id, usuario_nome, usuario_login, usuario_senha, perfil, is_active) VALUES (?, ?, ?, ?, ?, ?)"),
                    {2, QStringLiteral("Executor Saida"), QStringLiteral("executor-saida"), QStringLiteral("senha"), QStringLiteral("funcionario"), 1}),
                "should insert executor user");
    ok &= check(execSql(
                    QStringLiteral("INSERT INTO acessos (acesso_id, placa, marca, modelo, condutor, tipo, veiculo, data_acesso, hora_entrada, status, is_deleted, usuario_id) "
                                   "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"),
                    {1,
                     QStringLiteral("ABC1234"),
                     QStringLiteral("Marca X"),
                     QStringLiteral("Modelo Y"),
                     QStringLiteral("Condutor Z"),
                     QStringLiteral("funcionario"),
                     QStringLiteral("carro"),
                     QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")),
                     QTime::currentTime().toString(QStringLiteral("HH:mm:ss")),
                     1,
                     0,
                     1}),
                "should insert access row");

    AuthenticatedUser executor;
    executor.id = 2;
    executor.name = QStringLiteral("Executor Saida");
    executor.role = QStringLiteral("funcionario");

    QString errorMsg;
    ok &= check(AcessosRepository::concluirSaida(1, executor, false, errorMsg),
                "different authenticated user should be able to conclude saida");
    ok &= check(errorMsg.isEmpty(), "concluirSaida should not leave an error on success");

    QSqlQuery auditQuery;
    ok &= check(auditQuery.exec(QStringLiteral("SELECT status, usuario_id, data_saida, hora_saida FROM acessos WHERE acesso_id = 1"))
                && auditQuery.next(),
                "concluded access row should exist");
    if (auditQuery.isActive()) {
        ok &= check(auditQuery.value(0).toInt() == 0, "access status should become closed");
        ok &= check(auditQuery.value(1).toInt() == 1, "creator should stay attached to access row");
    }

    QString auditError;
    const AcessoAuditoriaEntries entries = AcessosRepository::listarAuditoriaPorAcesso(1, auditError);
    ok &= check(auditError.isEmpty(), "audit listing should load");
    ok &= check(!entries.isEmpty(), "audit listing should contain a row");
    if (!entries.isEmpty()) {
        const AcessoAuditoriaEntry &entry = entries.first();
        ok &= check(entry.ator == QStringLiteral("Executor Saida"), "audit should show executor name");
        ok &= check(entry.adicionadoPor == QStringLiteral("Dono Acesso"), "audit should show creator name");
        ok &= check(entry.acao == QStringLiteral("concluir_saida"), "audit should record exit action");
    }

    AuthenticatedUser otherUser;
    otherUser.id = 2;
    otherUser.name = QStringLiteral("Executor Saida");
    otherUser.role = QStringLiteral("funcionario");

    QString deleteError;
    ok &= check(!AcessosRepository::excluirAcesso(1, QStringLiteral("Teste"), otherUser, false, deleteError),
                "delete should still enforce ownership/admin rules");
    ok &= check(!deleteError.isEmpty(), "delete rejection should explain the reason");

    return ok ? 0 : 1;
}
