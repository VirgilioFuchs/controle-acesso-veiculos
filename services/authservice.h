#ifndef AUTHSERVICE_H
#define AUTHSERVICE_H

#include <QString>

struct AuthenticatedUser;

enum class AuthLoginResult
{
    Success,
    InvalidCredentials,
    IdentityConflict,
    Error
};

enum class AuthRegisterResult
{
    Success,
    DuplicateLogin,
    InvalidLogin,
    Error
};

class AuthService
{
public:
    static AuthLoginResult entrar(const QString &login,
                                  const QString &senha,
                                  AuthenticatedUser &outUser,
                                  QString *errorMsg = nullptr);
    static AuthRegisterResult cadastrarUsuario(const QString &nome,
                                               const QString &login,
                                               const QString &senha,
                                               QString *errorMsg = nullptr,
                                               const QString &role = QStringLiteral("funcionario"));
};

#endif // AUTHSERVICE_H
