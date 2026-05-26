#include "utils.h"

#include <QByteArray>
#include <QStringList>
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>

namespace {

constexpr int kPbkdf2Iterations = 210000;
constexpr int kDerivedKeyLength = 32;
constexpr int kSaltLength = 16;
const QString kHashScheme = QStringLiteral("pbkdf2_sha256");
const QByteArray kLegacySalt = QByteArrayLiteral("A9f#21x");

QByteArray hmacSha256(const QByteArray &key, const QByteArray &message)
{
    return QMessageAuthenticationCode::hash(message, key, QCryptographicHash::Sha256);
}

QByteArray pbkdf2Sha256(const QByteArray &password,
                        const QByteArray &salt,
                        int iterations,
                        int derivedKeyLength)
{
    const int hashLength = 32;
    const int blockCount = (derivedKeyLength + hashLength - 1) / hashLength;

    QByteArray derivedKey;
    derivedKey.reserve(blockCount * hashLength);

    for (int blockIndex = 1; blockIndex <= blockCount; ++blockIndex) {
        QByteArray saltBlock = salt;
        saltBlock.append(char((blockIndex >> 24) & 0xff));
        saltBlock.append(char((blockIndex >> 16) & 0xff));
        saltBlock.append(char((blockIndex >> 8) & 0xff));
        saltBlock.append(char(blockIndex & 0xff));

        QByteArray u = hmacSha256(password, saltBlock);
        QByteArray t = u;
        for (int iteration = 1; iteration < iterations; ++iteration) {
            u = hmacSha256(password, u);
            for (int i = 0; i < t.size(); ++i) {
                t[i] = static_cast<char>(t[i] ^ u[i]);
            }
        }

        derivedKey.append(t);
    }

    derivedKey.truncate(derivedKeyLength);
    return derivedKey;
}

QByteArray gerarSaltAleatorio()
{
    QByteArray salt(kSaltLength, '\0');
    for (int i = 0; i < salt.size(); ++i) {
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    return salt;
}

QString montarHashPbkdf2(const QString &senha)
{
    const QByteArray salt = gerarSaltAleatorio();
    const QByteArray derivedKey = pbkdf2Sha256(senha.toUtf8(), salt, kPbkdf2Iterations, kDerivedKeyLength);

    return QStringLiteral("%1$%2$%3$%4")
        .arg(kHashScheme)
        .arg(kPbkdf2Iterations)
        .arg(QString::fromLatin1(salt.toHex()))
        .arg(QString::fromLatin1(derivedKey.toHex()));
}

QByteArray montarHashLegado(const QString &senha)
{
    return QCryptographicHash::hash(kLegacySalt + senha.toUtf8(), QCryptographicHash::Sha256).toHex();
}

bool compararTempoConstante(const QByteArray &lhs, const QByteArray &rhs)
{
    if (lhs.size() != rhs.size()) {
        return false;
    }

    quint8 diff = 0;
    for (int i = 0; i < lhs.size(); ++i) {
        diff |= static_cast<quint8>(lhs.at(i) ^ rhs.at(i));
    }

    return diff == 0;
}

bool extrairHashPbkdf2(const QString &hashArmazenado,
                       int &iterations,
                       QByteArray &salt,
                       QByteArray &derivedKey)
{
    const QStringList parts = hashArmazenado.split('$');
    if (parts.size() != 4 || parts.at(0) != kHashScheme) {
        return false;
    }

    bool ok = false;
    const int parsedIterations = parts.at(1).toInt(&ok);
    if (!ok || parsedIterations <= 0 || parts.at(2).size() % 2 != 0 || parts.at(3).size() % 2 != 0) {
        return false;
    }

    const QByteArray parsedSalt = QByteArray::fromHex(parts.at(2).toLatin1());
    const QByteArray parsedKey = QByteArray::fromHex(parts.at(3).toLatin1());
    if (parsedSalt.isEmpty() || parsedKey.isEmpty()) {
        return false;
    }

    iterations = parsedIterations;
    salt = parsedSalt;
    derivedKey = parsedKey;
    return true;
}

} // namespace

QString Utils::criptografarSenhaHash(const QString &senha)
{
    return montarHashPbkdf2(senha);
}

bool Utils::verificarSenha(const QString &senha, const QString &hashArmazenado)
{
    int iterations = 0;
    QByteArray salt;
    QByteArray expectedDerivedKey;
    if (extrairHashPbkdf2(hashArmazenado, iterations, salt, expectedDerivedKey)) {
        const QByteArray actualDerivedKey = pbkdf2Sha256(
            senha.toUtf8(), salt, iterations, expectedDerivedKey.size());
        return compararTempoConstante(actualDerivedKey, expectedDerivedKey);
    }

    return QString::fromLatin1(montarHashLegado(senha)) == hashArmazenado;
}
