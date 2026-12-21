#include "core/SessionContext.h"

namespace attendance {

void SessionContext::signIn(const User &user)
{
    User stored = user;
    // Хэш и соль пароля после входа не нужны, в памяти их не держим.
    stored.passwordHash.fill('\0');
    stored.passwordSalt.fill('\0');
    stored.passwordHash.clear();
    stored.passwordSalt.clear();
    m_user = stored;
}

void SessionContext::signOut()
{
    m_user.reset();
}

bool SessionContext::isAuthenticated() const
{
    return m_user.has_value();
}

bool SessionContext::hasRole(UserRole role) const
{
    return m_user.has_value() && m_user->role == role;
}

qint64 SessionContext::userId() const
{
    return m_user ? m_user->id : 0;
}

QString SessionContext::login() const
{
    return m_user ? m_user->login : QString();
}

QString SessionContext::fullName() const
{
    return m_user ? m_user->fullName : QString();
}

std::optional<UserRole> SessionContext::role() const
{
    if (!m_user) {
        return std::nullopt;
    }
    return m_user->role;
}

} // namespace attendance
