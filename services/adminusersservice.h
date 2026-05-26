#ifndef ADMINUSERSSERVICE_H
#define ADMINUSERSSERVICE_H

#include <QList>
#include <QString>

#include "../repositories/userrepository.h"
#include "adminuserauthorizationservice.h"
#include "authservice.h"

class AdminUsersService
{
public:
    QList<UserListEntry> loadUsers(QString &errorMsg) const;

    AuthRegisterResult createUser(const QString &nome,
                                  const QString &login,
                                  const QString &senha,
                                  const QString &role,
                                  QString *errorMsg = nullptr) const;

    AdminUserMutationResult canDeactivateUser(const AuthenticatedUser &executor,
                                              int targetUserId,
                                              QString *message = nullptr) const;

    AdminUserMutationResult deactivateUser(const AuthenticatedUser &executor,
                                           int targetUserId,
                                           QString *message = nullptr) const;
};

#endif // ADMINUSERSSERVICE_H
