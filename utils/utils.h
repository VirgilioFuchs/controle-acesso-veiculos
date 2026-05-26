#ifndef UTILS_H
#define UTILS_H

#include <QString>

class Utils
{
public:
    static QString criptografarSenhaHash(const QString &senha);
    static bool verificarSenha(const QString &senha, const QString &hashArmazenado);
};

#endif // UTILS_H
