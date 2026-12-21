#include "repositories/AuditRepository.h"

#include <QVariant>

#include <algorithm>

namespace attendance {

namespace {
constexpr int kMaxActionLength = 60;
constexpr int kMaxDetailsLength = 300;
constexpr int kMaxAuditRows = 1000;
}

AuditRepository::AuditRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

bool AuditRepository::append(qint64 userId, const QString &userLogin, const QString &action,
                             const QString &details) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO audit_log (user_id, user_login, action, details) "
            "VALUES (:userId, :login, :action, :details)"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":userId"), userId > 0 ? QVariant(userId) : QVariant());
    query.bindValue(QStringLiteral(":login"), notNull(userLogin));
    query.bindValue(QStringLiteral(":action"), action.left(kMaxActionLength));
    query.bindValue(QStringLiteral(":details"), notNull(details.left(kMaxDetailsLength)));
    return execute(query, "AuditRepository::append");
}

QVector<AuditEntry> AuditRepository::findRecent(int limit) const
{
    QVector<AuditEntry> entries;
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "SELECT id, user_login, action, details, created_at FROM audit_log "
            "ORDER BY id DESC LIMIT :limit"))) {
        return entries;
    }
    query.bindValue(QStringLiteral(":limit"), std::clamp(limit, 1, kMaxAuditRows));
    if (!execute(query, "AuditRepository::findRecent")) {
        return entries;
    }
    while (query.next()) {
        AuditEntry entry;
        entry.id = query.value(0).toLongLong();
        entry.userLogin = query.value(1).toString();
        entry.action = query.value(2).toString();
        entry.details = query.value(3).toString();
        entry.createdAt = QDateTime::fromString(query.value(4).toString(), QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        entries.push_back(entry);
    }
    return entries;
}

} // namespace attendance
