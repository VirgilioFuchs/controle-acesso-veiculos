#ifndef ADMINUSERAUTHORIZATIONSERVICE_H
#define ADMINUSERAUTHORIZATIONSERVICE_H

#include <QString>

#include "authenticateduser.h"

enum class AdminUserMutationResult
{
    Success,
    InvalidExecutor,
    Unauthorized,
    SelfDeactivationForbidden,
    InvalidTarget,
    NotFoundOrInactive,
    Error
};

class AdminUserAuthorizationService
{
public:
    static AdminUserMutationResult canDeactivateUser(const AuthenticatedUser &executor,
                                                     int targetUserId,
                                                     QString *message = nullptr);

    static AdminUserMutationResult deactivateUser(const AuthenticatedUser &executor,
                                                  int targetUserId,
                                                  QString *message = nullptr);
};

#endif // ADMINUSERAUTHORIZATIONSERVICE_H
