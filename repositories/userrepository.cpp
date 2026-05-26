#include "userrepository.h"

#include "../services/authenticateduser.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

QString normalizedRole(const QString &role)
{
    const QString normalized = role.trimmed().toLower();
    return normalized == QStringLiteral("admin") ? QStringLiteral("admin")
                                                 : QStringLiteral("funcionario");
}

QString normalizedLogin(const QString &login)
{
    return login.trimmed();
}

} // namespace

UserAddResult UserRepository::adicionarUsuario(const QString &nome,
                                               const QString &login,
                                               const QString &hash,
                                               QString *errorMsg,
                                               const QString &role)
{
    const QString normalized = normalizedLogin(login);
    if (normalized.isEmpty()) {
        if (errorMsg) {
            *errorMsg = QStringLiteral("Login invalido.");
        }
        return UserAddResult::InvalidLogin;
    }

    QSqlQuery query;
    query.prepare(
        "INSERT INTO usuarios (usuario_nome, usuario_login, usuario_senha, perfil, is_active) "
        "VALUES (?, ?, ?, ?, 1)");
    query.addBindValue(nome);
    query.addBindValue(normalized);
    query.addBindValue(hash);
    query.addBindValue(normalizedRole(role));

    if (!query.exec()) {
        const QString message = query.lastError().text();
        if (errorMsg) {
            *errorMsg = message;
        }
        if (message.contains(QStringLiteral("UNIQUE"), Qt::CaseInsensitive)
            || message.contains(QStringLiteral("constraint"), Qt::CaseInsensitive)) {
            if (errorMsg) {
                *errorMsg = QStringLiteral("Ja existe um usuario com este login.");
            }
            return UserAddResult::DuplicateLogin;
        }
        qDebug() << message;
        return UserAddResult::Error;
    }

    if (errorMsg) {
        errorMsg->clear();
    }
    return UserAddResult::Success;
}

UserLookupResult UserRepository::buscarUsuarioPorLogin(const QString &login,
                                                       QString &outHash,
                                                       AuthenticatedUser &outUser,
                                                       QString *errorMsg)
{
    outHash.clear();
    outUser = AuthenticatedUser();

    const QString normalized = normalizedLogin(login);
    if (normalized.isEmpty()) {
        if (errorMsg) {
            *errorMsg = QStringLiteral("Login invalido.");
        }
        return UserLookupResult::NotFound;
    }

    QSqlQuery query;
    query.prepare(
        "SELECT usuario_id, usuario_nome, usuario_senha, perfil "
        "FROM usuarios "
        "WHERE trim(usuario_login) = ? COLLATE NOCASE AND is_active = 1 "
        "ORDER BY usuario_id");
    query.addBindValue(normalized);

    if (!query.exec()) {
        qDebug() << "Erro no SELECT:" << query.lastError();
        if (errorMsg) {
            *errorMsg = query.lastError().text();
        }
        return UserLookupResult::Error;
    }

    int matches = 0;
    while (query.next()) {
        ++matches;
        if (matches == 1) {
            outUser.id = query.value(0).toInt();
            outUser.name = query.value(1).toString();
            outUser.role = normalizedRole(query.value(3).toString());
            outHash = query.value(2).toString();
        }
    }

    if (matches == 0) {
        return UserLookupResult::NotFound;
    }
    if (matches > 1) {
        outHash.clear();
        outUser = AuthenticatedUser();
        if (errorMsg) {
            *errorMsg = QStringLiteral("Conflito de identidade: mais de um usuario ativo usa este login.");
        }
        return UserLookupResult::IdentityConflict;
    }

    if (errorMsg) {
        errorMsg->clear();
    }
    return UserLookupResult::Found;
}

QList<UserListEntry> UserRepository::listarUsuarios(QString &errorMsg)
{
    QList<UserListEntry> users;
    QSqlQuery query;
    query.prepare(
        "SELECT usuario_id, usuario_nome, usuario_login, COALESCE(perfil, 'funcionario'), is_active "
        "FROM usuarios "
        "ORDER BY is_active DESC, lower(usuario_nome), usuario_id");

    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return users;
    }

    while (query.next()) {
        UserListEntry entry;
        entry.id = query.value(0).toInt();
        entry.nome = query.value(1).toString();
        entry.login = query.value(2).toString();
        entry.role = normalizedRole(query.value(3).toString());
        entry.isActive = query.value(4).toBool();
        users.append(entry);
    }

    return users;
}

bool UserRepository::desativarUsuario(int userId, QString &errorMsg)
{
    if (userId < 0) {
        errorMsg = QStringLiteral("Usuario invalido.");
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE usuarios SET is_active = 0 WHERE usuario_id = ? AND is_active = 1");
    query.addBindValue(userId);

    if (!query.exec()) {
        errorMsg = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMsg = QStringLiteral("Usuario nao encontrado ou ja desativado.");
        return false;
    }

    return true;
}
