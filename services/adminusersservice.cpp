#include "adminusersservice.h"

#include "../repositories/userrepository.h"
#include "authservice.h"

QList<UserListEntry> AdminUsersService::loadUsers(QString &errorMsg) const
{
    return UserRepository::listarUsuarios(errorMsg);
}

AuthRegisterResult AdminUsersService::createUser(const QString &nome,
                                                 const QString &login,
                                                 const QString &senha,
                                                 const QString &role,
                                                 QString *errorMsg) const
{
    return AuthService::cadastrarUsuario(nome, login, senha, errorMsg, role);
}

AdminUserMutationResult AdminUsersService::canDeactivateUser(const AuthenticatedUser &executor,
                                                             int targetUserId,
                                                             QString *message) const
{
    return AdminUserAuthorizationService::canDeactivateUser(executor, targetUserId, message);
}

AdminUserMutationResult AdminUsersService::deactivateUser(const AuthenticatedUser &executor,
                                                          int targetUserId,
                                                          QString *message) const
{
    return AdminUserAuthorizationService::deactivateUser(executor, targetUserId, message);
}
