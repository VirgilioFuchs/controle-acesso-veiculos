#include "validators.h"

#include <QRegularExpression>

QString Validators::sanitizePlate(const QString &text)
{
    QString normalized = text.trimmed().toUpper();
    normalized.remove(QRegularExpression("[^A-Z0-9]"));
    return normalized;
}

QString Validators::formatPlateStorage(const QString &text)
{
    const QString normalized = sanitizePlate(text);
    if (normalized.length() <= 3) {
        return normalized;
    }

    return QStringLiteral("%1%2").arg(normalized.left(3), normalized.mid(3));
}

QString Validators::formatPlateDisplay(const QString &text)
{
    const QString storage = formatPlateStorage(text);
    const QString normalized = sanitizePlate(storage);
    if (isMercosulPlate(normalized)) {
        return normalized;
    }

    if (isLegacyPlate(normalized)) {
        return storage;
    }

    return storage;
}

bool Validators::isLegacyPlate(const QString &plate)
{
    static const QRegularExpression legacyPattern("^[A-Z]{3}[0-9]{4}$");
    return legacyPattern.match(sanitizePlate(plate)).hasMatch();
}

bool Validators::isMercosulPlate(const QString &plate)
{
    static const QRegularExpression mercosulPattern("^[A-Z]{3}[0-9][A-Z][0-9]{2}$");
    return mercosulPattern.match(sanitizePlate(plate)).hasMatch();
}

bool Validators::isValidPlate(const QString &plate)
{
    const QString normalized = sanitizePlate(plate);
    return isLegacyPlate(normalized) || isMercosulPlate(normalized);
}
