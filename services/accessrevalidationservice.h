#ifndef ACCESSREVALIDATIONSERVICE_H
#define ACCESSREVALIDATIONSERVICE_H

#include <QElapsedTimer>

#include "authenticateduser.h"

class AccessRevalidationService
{
public:
    static constexpr qint64 DefaultReuseWindowMs = 30 * 60 * 1000;

    explicit AccessRevalidationService(qint64 reuseWindowMs = DefaultReuseWindowMs);

    bool hasFreshValidation(const AuthenticatedUser &currentUser) const;
    bool requiresValidation(const AuthenticatedUser &currentUser) const;
    void markValidated(const AuthenticatedUser &currentUser);
    void invalidate();

private:
    qint64 m_reuseWindowMs;
    int m_lastValidatedUserId = -1;
    QElapsedTimer m_lastValidatedAt;
};

#endif // ACCESSREVALIDATIONSERVICE_H
