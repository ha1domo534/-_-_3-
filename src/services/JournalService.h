#pragma once

#include "core/Entities.h"
#include "database/DatabaseManager.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/DisciplineRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "services/ServiceBase.h"

#include <QVector>

namespace attendance {

struct LessonInput {
    QString dateText;   // ДД.ММ.ГГГГ
    QString pairText;   // номер пары
    QString typeValue;  // lecture / practice / lab
    QString topic;
};

// Журнал посещаемости: занятия и ведомости отметок.
class JournalService : public ServiceBase
{
public:
    JournalService(DatabaseManager &database, LessonRepository &lessons, AttendanceRepository &attendance,
                   GroupRepository &groups, DisciplineRepository &disciplines, AuditRepository &audit,
                   SessionContext &session);

    QVector<Lesson> lessons(qint64 groupId, qint64 disciplineId) const;
    std::optional<Lesson> lesson(qint64 lessonId) const;

    OperationResult createLesson(qint64 groupId, qint64 disciplineId, const LessonInput &input);
    OperationResult removeLesson(qint64 lessonId);

    QVector<AttendanceMark> loadSheet(qint64 lessonId, bool *hasSavedMarks) const;

    // Сохраняет ведомость целиком в одной транзакции. Отметки студентов
    // другой группы отклоняются.
    OperationResult saveSheet(qint64 lessonId, const QVector<AttendanceMark> &marks);

private:
    DatabaseManager &m_database;
    LessonRepository &m_lessons;
    AttendanceRepository &m_attendance;
    GroupRepository &m_groups;
    DisciplineRepository &m_disciplines;
};

} // namespace attendance
