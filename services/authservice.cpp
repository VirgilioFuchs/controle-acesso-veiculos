#include "authservice.h"

#include "../repositories/userrepository.h"
#include "authenticateduser.h"
#include "../utils/utils.h"

AuthLoginResult AuthService::entrar(const QString &login,
                                    const QString &senha,
                                    AuthenticatedUser &outUser,
                                    QString *errorMsg)
{
    QString hashArmazenado;
    AuthenticatedUser fetchedUser;
    const UserLookupResult lookupResult =
        UserRepository::buscarUsuarioPorLogin(login, hashArmazenado, fetchedUser, errorMsg);
    if (lookupResult == UserLookupResult::IdentityConflict) {
        outUser = AuthenticatedUser();
        return AuthLoginResult::IdentityConflict;
    }
    if (lookupResult == UserLookupResult::Error) {
        outUser = AuthenticatedUser();
        return AuthLoginResult::Error;
    }
    if (lookupResult != UserLookupResult::Found) {
        outUser = AuthenticatedUser();
        if (errorMsg) {
            errorMsg->clear();
        }
        return AuthLoginResult::InvalidCredentials;
    }

    if (!Utils::verificarSenha(senha, hashArmazenado)) {
        outUser = AuthenticatedUser();
        if (errorMsg) {
            errorMsg->clear();
        }
        return AuthLoginResult::InvalidCredentials;
    }

    outUser = fetchedUser;
    if (errorMsg) {
        errorMsg->clear();
    }
    return AuthLoginResult::Success;
}

AuthRegisterResult AuthService::cadastrarUsuario(const QString &nome,
                                                 const QString &login,
                                                 const QString &senha,
                                                 QString *errorMsg,
                                                 const QString &role)
{
    const QString hash = Utils::criptografarSenhaHash(senha);
    switch (UserRepository::adicionarUsuario(nome, login, hash, errorMsg, role)) {
    case UserAddResult::Success:
        return AuthRegisterResult::Success;
    case UserAddResult::DuplicateLogin:
        return AuthRegisterResult::DuplicateLogin;
    case UserAddResult::InvalidLogin:
        return AuthRegisterResult::InvalidLogin;
    case UserAddResult::Error:
    default:
        return AuthRegisterResult::Error;
    }
}
