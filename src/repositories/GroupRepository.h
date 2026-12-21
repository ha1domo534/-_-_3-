#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

#include <optional>

namespace attendance {

class GroupRepository : public RepositoryBase
{
public:
    explicit GroupRepository(DatabaseManager &database);

    QVector<Group> findAll() const;
    std::optional<Group> findById(qint64 id) const;
    std::optional<qint64> insert(const Group &group) const;
    bool update(const Group &group) const;
    bool remove(qint64 id) const;
};

} // namespace attendance
