#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

#include <optional>

namespace attendance {

class StudentRepository : public RepositoryBase
{
public:
    explicit StudentRepository(DatabaseManager &database);

    // groupId == 0 — студенты всех групп.
    QVector<Student> findByGroup(qint64 groupId) const;
    std::optional<Student> findById(qint64 id) const;
    std::optional<qint64> insert(const Student &student) const;
    bool update(const Student &student) const;
    bool remove(qint64 id) const;
};

} // namespace attendance
