#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

namespace attendance {

// Журнал действий пользователей. Записи только добавляются.
class AuditRepository : public RepositoryBase
{
public:
    explicit AuditRepository(DatabaseManager &database);

    bool append(qint64 userId, const QString &userLogin, const QString &action,
                const QString &details) const;
    QVector<AuditEntry> findRecent(int limit) const;
};

} // namespace attendance
