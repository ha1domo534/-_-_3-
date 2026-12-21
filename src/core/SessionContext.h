#pragma once

#include "core/Entities.h"

#include <optional>

namespace attendance {

// Сведения о пользователе, вошедшем в систему.
// Хранится в одном экземпляре и передаётся сервисам по ссылке.
class SessionContext
{
public:
    void signIn(const User &user);
    void signOut();

    bool isAuthenticated() const;
    bool hasRole(UserRole role) const;

    qint64 userId() const;
    QString login() const;
    QString fullName() const;
    std::optional<UserRole> role() const;

private:
    std::optional<User> m_user;
};

} // namespace attendance
