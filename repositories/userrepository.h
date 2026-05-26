#ifndef USERREPOSITORY_H
#define USERREPOSITORY_H

#include <QList>
#include <QString>

struct AuthenticatedUser;

struct UserListEntry
{
    int id = -1;
    QString nome;
    QString login;
    QString role;
    bool isActive = false;
};

enum class UserAddResult
{
    Success,
    DuplicateLogin,
    InvalidLogin,
    Error
};

enum class UserLookupResult
{
    Found,
    NotFound,
    IdentityConflict,
    Error
};

class UserRepository
{
public:
    static UserAddResult adicionarUsuario(const QString &nome,
                                          const QString &login,
                                          const QString &hash,
                                          QString *errorMsg = nullptr,
                                          const QString &role = QStringLiteral("funcionario"));

    static UserLookupResult buscarUsuarioPorLogin(const QString &login,
                                                  QString &outHash,
                                                  AuthenticatedUser &outUser,
                                                  QString *errorMsg = nullptr);

    static QList<UserListEntry> listarUsuarios(QString &errorMsg);
    static bool desativarUsuario(int userId, QString &errorMsg);
};

#endif // USERREPOSITORY_H
