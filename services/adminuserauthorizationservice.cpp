#include "adminuserauthorizationservice.h"

#include "../repositories/userrepository.h"

namespace {

void setMessage(QString *message, const QString &value)
{
    if (message) {
        *message = value;
    }
}

} // namespace

AdminUserMutationResult AdminUserAuthorizationService::canDeactivateUser(const AuthenticatedUser &executor,
                                                                         int targetUserId,
                                                                         QString *message)
{
    if (!executor.isValid()) {
        setMessage(message, QStringLiteral("Usuario executor invalido."));
        return AdminUserMutationResult::InvalidExecutor;
    }

    if (!executor.isAdmin()) {
        setMessage(message, QStringLiteral("Apenas administradores podem desativar usuarios."));
        return AdminUserMutationResult::Unauthorized;
    }

    if (targetUserId < 0) {
        setMessage(message, QStringLiteral("Usuario invalido."));
        return AdminUserMutationResult::InvalidTarget;
    }

    if (targetUserId == executor.id) {
        setMessage(message, QStringLiteral("Nao e permitido desativar o admin logado por esta tela."));
        return AdminUserMutationResult::SelfDeactivationForbidden;
    }

    setMessage(message, QString());
    return AdminUserMutationResult::Success;
}

AdminUserMutationResult AdminUserAuthorizationService::deactivateUser(const AuthenticatedUser &executor,
                                                                      int targetUserId,
                                                                      QString *message)
{
    const AdminUserMutationResult allowed = canDeactivateUser(executor, targetUserId, message);
    if (allowed != AdminUserMutationResult::Success) {
        return allowed;
    }

    QString repositoryError;
    if (!UserRepository::desativarUsuario(targetUserId, repositoryError)) {
        if (repositoryError == QStringLiteral("Usuario nao encontrado ou ja desativado.")) {
            setMessage(message, repositoryError);
            return AdminUserMutationResult::NotFoundOrInactive;
        }

        setMessage(message, repositoryError);
        return AdminUserMutationResult::Error;
    }

    setMessage(message, QString());
    return AdminUserMutationResult::Success;
}
