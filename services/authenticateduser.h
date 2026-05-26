#ifndef AUTHENTICATEDUSER_H
#define AUTHENTICATEDUSER_H

#include <QString>

struct AuthenticatedUser
{
    int id = -1;
    QString name;
    QString role = QStringLiteral("funcionario");

    bool isValid() const
    {
        return id >= 0;
    }

    bool isAdmin() const
    {
        return role.trimmed().compare(QStringLiteral("admin"), Qt::CaseInsensitive) == 0;
    }
};

#endif // AUTHENTICATEDUSER_H
