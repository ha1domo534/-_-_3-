#pragma once

#include "core/Entities.h"
#include "repositories/RepositoryBase.h"

#include <QVector>

namespace attendance {

class AttendanceRepository : public RepositoryBase
{
public:
    explicit AttendanceRepository(DatabaseManager &database);

    // Ведомость занятия: все студенты группы и их отметки.
    // hasSavedMarks сообщает, заполнялась ли ведомость ранее.
    QVector<AttendanceMark> findSheet(qint64 lessonId, qint64 groupId, bool *hasSavedMarks) const;

    // Вставка или обновление отметок. Транзакцией управляет вызывающий код.
    bool upsertMarks(qint64 lessonId, const QVector<AttendanceMark> &marks) const;

    // Сводка по студентам группы за период. disciplineId == 0 — все дисциплины.
    QVector<StudentStatistics> aggregateByStudent(qint64 groupId, qint64 disciplineId,
                                                  const QDate &from, const QDate &to) const;
};

} // namespace attendance
