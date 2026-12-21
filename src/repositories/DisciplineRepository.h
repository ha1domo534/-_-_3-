#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

#include <optional>

namespace attendance {

class DisciplineRepository : public RepositoryBase
{
public:
    explicit DisciplineRepository(DatabaseManager &database);

    QVector<Discipline> findAll() const;
    std::optional<Discipline> findById(qint64 id) const;
    std::optional<qint64> insert(const Discipline &discipline) const;
    bool update(const Discipline &discipline) const;
    bool remove(qint64 id) const;
};

} // namespace attendance
