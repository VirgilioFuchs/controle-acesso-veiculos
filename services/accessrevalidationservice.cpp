#include "accessrevalidationservice.h"

AccessRevalidationService::AccessRevalidationService(qint64 reuseWindowMs)
    : m_reuseWindowMs(reuseWindowMs)
{
}

bool AccessRevalidationService::hasFreshValidation(const AuthenticatedUser &currentUser) const
{
    if (!currentUser.isValid()) {
        return false;
    }

    if (m_lastValidatedUserId != currentUser.id) {
        return false;
    }

    if (!m_lastValidatedAt.isValid()) {
        return false;
    }

    return !m_lastValidatedAt.hasExpired(m_reuseWindowMs);
}

bool AccessRevalidationService::requiresValidation(const AuthenticatedUser &currentUser) const
{
    return !hasFreshValidation(currentUser);
}

void AccessRevalidationService::markValidated(const AuthenticatedUser &currentUser)
{
    if (!currentUser.isValid()) {
        invalidate();
        return;
    }

    m_lastValidatedUserId = currentUser.id;
    m_lastValidatedAt.start();
}

void AccessRevalidationService::invalidate()
{
    m_lastValidatedUserId = -1;
    m_lastValidatedAt.invalidate();
}
