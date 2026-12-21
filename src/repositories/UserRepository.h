#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

#include <optional>

namespace attendance {

class UserRepository : public RepositoryBase
{
public:
    explicit UserRepository(DatabaseManager &database);

    int count() const;
    QVector<User> findAll() const;
    std::optional<User> findByLogin(const QString &login) const;
    std::optional<User> findById(qint64 id) const;
    std::optional<qint64> insert(const User &user) const;
    bool updatePassword(qint64 id, const QByteArray &hash, const QByteArray &salt) const;
    bool updateLoginState(qint64 id, int failedAttempts, const QDateTime &lockedUntil) const;
    bool remove(qint64 id) const;
    int countByRole(UserRole role) const;
};

} // namespace attendance
