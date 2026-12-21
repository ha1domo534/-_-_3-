#pragma once

#include "core/Entities.h"
#include "repositories/UserRepository.h"
#include "services/PasswordHasher.h"
#include "services/ServiceBase.h"

#include <QVector>

#include <functional>

namespace attendance {

// Аутентификация, первичная настройка и управление учётными записями.
class AuthService : public ServiceBase
{
public:
    using Clock = std::function<QDateTime()>;

    static constexpr int kMaxFailedAttempts = 5;
    static constexpr int kLockSeconds = 5 * 60;

    AuthService(UserRepository &users, AuditRepository &audit, SessionContext &session,
                PasswordHasher hasher = PasswordHasher(),
                Clock clock = [] { return QDateTime::currentDateTime(); });

    // true, пока в системе нет ни одной учётной записи.
    bool needsInitialSetup() const;

    OperationResult createInitialAdministrator(const QString &login, const QString &fullName,
                                               const QString &password, const QString &confirmation);
    OperationResult login(const QString &login, const QString &password);
    void logout();
    OperationResult changePassword(const QString &currentPassword, const QString &newPassword,
                                   const QString &confirmation);

    QVector<User> listUsers() const;
    OperationResult createUser(const QString &login, const QString &fullName, const QString &password,
                               const QString &confirmation, const QString &roleValue);
    OperationResult removeUser(qint64 userId);

private:
    OperationResult validateNewAccount(const QString &login, const QString &fullName,
                                       const QString &password, const QString &confirmation) const;
    OperationResult storeUser(const QString &login, const QString &fullName, const QString &password,
                              UserRole role);
    void auditFor(qint64 userId, const QString &login, const QString &action, const QString &details = {});

    UserRepository &m_users;
    PasswordHasher m_hasher;
    Clock m_clock;
};

} // namespace attendance
