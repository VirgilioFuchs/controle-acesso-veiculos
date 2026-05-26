#ifndef VALIDATORS_H
#define VALIDATORS_H

#include <QString>

class Validators
{
public:
    static QString sanitizePlate(const QString &text);
    static QString formatPlateStorage(const QString &text);
    static QString formatPlateDisplay(const QString &text);
    static bool isLegacyPlate(const QString &plate);
    static bool isMercosulPlate(const QString &plate);
    static bool isValidPlate(const QString &plate);
};

#endif
