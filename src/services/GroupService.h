#pragma once

#include "core/Entities.h"
#include "repositories/GroupRepository.h"
#include "services/ServiceBase.h"

#include <QStringList>
#include <QVector>

namespace attendance {

class GroupService : public ServiceBase
{
public:
    GroupService(GroupRepository &groups, AuditRepository &audit, SessionContext &session);

    // Факультеты НГТУ, из которых выбирается значение в форме.
    static const QStringList &faculties();

    QVector<Group> list() const;
    OperationResult create(const QString &code, const QString &courseText, const QString &faculty);
    OperationResult update(qint64 id, const QString &code, const QString &courseText,
                           const QString &faculty);
    OperationResult remove(qint64 id);

private:
    OperationResult validate(const QString &code, const QString &courseText, const QString &faculty,
                             Group *out) const;

    GroupRepository &m_groups;
};

} // namespace attendance
