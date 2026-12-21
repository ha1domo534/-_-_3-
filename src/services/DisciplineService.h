#pragma once

#include "core/Entities.h"
#include "repositories/DisciplineRepository.h"
#include "services/ServiceBase.h"

#include <QVector>

namespace attendance {

class DisciplineService : public ServiceBase
{
public:
    DisciplineService(DisciplineRepository &disciplines, AuditRepository &audit, SessionContext &session);

    QVector<Discipline> list() const;
    OperationResult create(const QString &name, const QString &teacher, const QString &hoursText);
    OperationResult update(qint64 id, const QString &name, const QString &teacher, const QString &hoursText);
    OperationResult remove(qint64 id);

private:
    OperationResult validate(const QString &name, const QString &teacher, const QString &hoursText,
                             Discipline *out) const;

    DisciplineRepository &m_disciplines;
};

} // namespace attendance
