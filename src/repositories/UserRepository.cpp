#include "repositories/UserRepository.h"

#include <QVariant>

namespace attendance {

namespace {

const QString kSelectUsers = QStringLiteral(
    "SELECT id, login, full_name, role, password_hash, password_salt, failed_attempts, locked_until "
    "FROM users ");

User readUser(const QSqlQuery &query)
{
    User user;
    user.id = query.value(0).toLongLong();
    user.login = query.value(1).toString();
    user.fullName = query.value(2).toString();
    user.role = userRoleFromDb(query.value(3).toString()).value_or(UserRole::Teacher);
    user.passwordHash = query.value(4).toByteArray();
    user.passwordSalt = query.value(5).toByteArray();
    user.failedAttempts = query.value(6).toInt();
    if (!query.value(7).isNull()) {
        user.lockedUntil = QDateTime::fromString(query.value(7).toString(), Qt::ISODate);
    }
    return user;
}

} // namespace

UserRepository::UserRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

int UserRepository::count() const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("SELECT COUNT(*) FROM users"))
        || !execute(query, "UserRepository::count") || !query.next()) {
        return -1;
    }
    return query.value(0).toInt();
}

QVector<User> UserRepository::findAll() const
{
    QVector<User> users;
    QSqlQuery query(db());
    if (!prepare(query, kSelectUsers + QStringLiteral("ORDER BY role, login"))
        || !execute(query, "UserRepository::findAll")) {
        return users;
    }
    while (query.next()) {
        User user = readUser(query);
        user.passwordHash.clear();  // наружу из репозитория списком не отдаём
        user.passwordSalt.clear();
        users.push_back(user);
    }
    return users;
}

std::optional<User> UserRepository::findByLogin(const QString &login) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectUsers + QStringLiteral("WHERE login = :login"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":login"), login);
    if (!execute(query, "UserRepository::findByLogin") || !query.next()) {
        return std::nullopt;
    }
    return readUser(query);
}

std::optional<User> UserRepository::findById(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectUsers + QStringLiteral("WHERE id = :id"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":id"), id);
    if (!execute(query, "UserRepository::findById") || !query.next()) {
        return std::nullopt;
    }
    return readUser(query);
}

std::optional<qint64> UserRepository::insert(const User &user) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO users (login, full_name, role, password_hash, password_salt) "
            "VALUES (:login, :fullName, :role, :hash, :salt)"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":login"), user.login);
    query.bindValue(QStringLiteral(":fullName"), user.fullName);
    query.bindValue(QStringLiteral(":role"), toDbValue(user.role));
    query.bindValue(QStringLiteral(":hash"), user.passwordHash);
    query.bindValue(QStringLiteral(":salt"), user.passwordSalt);
    if (!execute(query, "UserRepository::insert")) {
        return std::nullopt;
    }
    return query.lastInsertId().toLongLong();
}

bool UserRepository::updatePassword(qint64 id, const QByteArray &hash, const QByteArray &salt) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "UPDATE users SET password_hash = :hash, password_salt = :salt WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":hash"), hash);
    query.bindValue(QStringLiteral(":salt"), salt);
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "UserRepository::updatePassword") && query.numRowsAffected() == 1;
}

bool UserRepository::updateLoginState(qint64 id, int failedAttempts, const QDateTime &lockedUntil) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "UPDATE users SET failed_attempts = :attempts, locked_until = :lockedUntil WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":attempts"), failedAttempts);
    query.bindValue(QStringLiteral(":lockedUntil"),
                    lockedUntil.isValid() ? QVariant(lockedUntil.toString(Qt::ISODate)) : QVariant());
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "UserRepository::updateLoginState");
}

bool UserRepository::remove(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("DELETE FROM users WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "UserRepository::remove") && query.numRowsAffected() == 1;
}

int UserRepository::countByRole(UserRole role) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("SELECT COUNT(*) FROM users WHERE role = :role"))) {
        return -1;
    }
    query.bindValue(QStringLiteral(":role"), toDbValue(role));
    if (!execute(query, "UserRepository::countByRole") || !query.next()) {
        return -1;
    }
    return query.value(0).toInt();
}

} // namespace attendance
