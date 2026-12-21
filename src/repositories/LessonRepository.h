#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

#include <optional>

namespace attendance {

class LessonRepository : public RepositoryBase
{
public:
    explicit LessonRepository(DatabaseManager &database);

    QVector<Lesson> findByGroupAndDiscipline(qint64 groupId, qint64 disciplineId) const;
    std::optional<Lesson> findById(qint64 id) const;
    std::optional<qint64> insert(const Lesson &lesson) const;
    bool remove(qint64 id) const;

    // disciplineId == 0 — по всем дисциплинам.
    int countInPeriod(qint64 groupId, qint64 disciplineId, const QDate &from, const QDate &to) const;
};

} // namespace attendance
