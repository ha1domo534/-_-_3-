#include "services/JournalService.h"

#include "database/TransactionGuard.h"
#include "validation/InputValidator.h"

#include <QSet>

namespace attendance {

JournalService::JournalService(DatabaseManager &database, LessonRepository &lessons,
                               AttendanceRepository &attendance, GroupRepository &groups,
                               DisciplineRepository &disciplines, AuditRepository &audit,
                               SessionContext &session)
    : ServiceBase(session, audit)
    , m_database(database)
    , m_lessons(lessons)
    , m_attendance(attendance)
    , m_groups(groups)
    , m_disciplines(disciplines)
{
}

QVector<Lesson> JournalService::lessons(qint64 groupId, qint64 disciplineId) const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::MarkAttendance) || groupId <= 0 || disciplineId <= 0) {
        return {};
    }
    return m_lessons.findByGroupAndDiscipline(groupId, disciplineId);
}

std::optional<Lesson> JournalService::lesson(qint64 lessonId) const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::MarkAttendance)) {
        return std::nullopt;
    }
    return m_lessons.findById(lessonId);
}

OperationResult JournalService::createLesson(qint64 groupId, qint64 disciplineId, const LessonInput &input)
{
    const OperationResult permission = checkPermission(Permission::MarkAttendance);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Group> group = m_groups.findById(groupId);
    if (!group) {
        return OperationResult::failure(QStringLiteral("Выберите группу"), QStringLiteral("group"));
    }
    const std::optional<Discipline> discipline = m_disciplines.findById(disciplineId);
    if (!discipline) {
        return OperationResult::failure(QStringLiteral("Выберите дисциплину"), QStringLiteral("discipline"));
    }

    Lesson lesson;
    lesson.groupId = groupId;
    lesson.disciplineId = disciplineId;

    ValidationResult check = InputValidator::parseDate(input.dateText, QStringLiteral("Дата"), &lesson.date);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("date"));
    }
    if (lesson.date.dayOfWeek() == Qt::Sunday) {
        return OperationResult::failure(QStringLiteral("Занятия в воскресенье не проводятся"),
                                        QStringLiteral("date"));
    }
    check = InputValidator::parseBoundedInt(input.pairText, InputValidator::kMinPair, InputValidator::kMaxPair,
                                            QStringLiteral("Номер пары"), &lesson.pairNumber);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("pair"));
    }
    const std::optional<LessonType> type = lessonTypeFromDb(input.typeValue);
    if (!type) {
        return OperationResult::failure(QStringLiteral("Выберите вид занятия"), QStringLiteral("type"));
    }
    lesson.type = *type;
    lesson.topic = InputValidator::normalize(input.topic);
    check = InputValidator::validateFreeText(lesson.topic, QStringLiteral("Тема"), InputValidator::kMaxTopicLength);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("topic"));
    }

    const std::optional<qint64> id = m_lessons.insert(lesson);
    if (!id) {
        return storageFailure(m_lessons.lastErrorKind(),
                              QStringLiteral("У группы уже есть занятие в эту дату на этой паре"),
                              QStringLiteral("pair"));
    }
    audit(QStringLiteral("Добавление занятия"),
          QStringLiteral("%1, %2, %3, пара %4")
              .arg(group->code, discipline->name, lesson.date.toString(QStringLiteral("dd.MM.yyyy")))
              .arg(lesson.pairNumber));
    return OperationResult::success(QStringLiteral("Занятие добавлено"), *id);
}

OperationResult JournalService::removeLesson(qint64 lessonId)
{
    const OperationResult permission = checkPermission(Permission::MarkAttendance);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Lesson> lesson = m_lessons.findById(lessonId);
    if (!lesson) {
        return OperationResult::failure(QStringLiteral("Занятие не найдено"));
    }
    if (!m_lessons.remove(lessonId)) {
        return storageFailure(m_lessons.lastErrorKind(), {});
    }
    audit(QStringLiteral("Удаление занятия"),
          QStringLiteral("%1, пара %2").arg(lesson->date.toString(QStringLiteral("dd.MM.yyyy"))).arg(lesson->pairNumber));
    return OperationResult::success(QStringLiteral("Занятие удалено вместе с отметками"));
}

QVector<AttendanceMark> JournalService::loadSheet(qint64 lessonId, bool *hasSavedMarks) const
{
    if (hasSavedMarks != nullptr) {
        *hasSavedMarks = false;
    }
    if (!AccessPolicy::isAllowed(m_session, Permission::MarkAttendance)) {
        return {};
    }
    const std::optional<Lesson> lesson = m_lessons.findById(lessonId);
    if (!lesson) {
        return {};
    }
    return m_attendance.findSheet(lessonId, lesson->groupId, hasSavedMarks);
}

OperationResult JournalService::saveSheet(qint64 lessonId, const QVector<AttendanceMark> &marks)
{
    const OperationResult permission = checkPermission(Permission::MarkAttendance);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Lesson> lesson = m_lessons.findById(lessonId);
    if (!lesson) {
        return OperationResult::failure(QStringLiteral("Занятие не найдено"));
    }

    // Допустимые студенты — только из группы, для которой создано занятие.
    QSet<qint64> allowedStudents;
    for (const AttendanceMark &mark : m_attendance.findSheet(lessonId, lesson->groupId, nullptr)) {
        allowedStudents.insert(mark.studentId);
    }

    QVector<AttendanceMark> cleaned;
    cleaned.reserve(marks.size());
    QSet<qint64> seen;
    int absentCount = 0;
    for (const AttendanceMark &mark : marks) {
        if (!allowedStudents.contains(mark.studentId) || seen.contains(mark.studentId)) {
            return OperationResult::failure(QStringLiteral("Ведомость содержит посторонние записи"));
        }
        seen.insert(mark.studentId);

        AttendanceMark item = mark;
        item.note = InputValidator::normalize(mark.note);
        const ValidationResult check = InputValidator::validateFreeText(
            item.note, QStringLiteral("Примечание"), InputValidator::kMaxNoteLength);
        if (!check.ok) {
            return OperationResult::failure(
                QStringLiteral("%1: %2").arg(mark.studentName, check.message), QStringLiteral("note"));
        }
        if (item.status == AttendanceStatus::Absent) {
            ++absentCount;
        }
        cleaned.push_back(item);
    }

    TransactionGuard transaction(m_database.database());
    if (!transaction.isActive()) {
        return OperationResult::failure(QStringLiteral("Не удалось начать транзакцию"));
    }
    if (!m_attendance.upsertMarks(lessonId, cleaned)) {
        return storageFailure(m_attendance.lastErrorKind(), {});
    }
    if (!transaction.commit()) {
        return OperationResult::failure(QStringLiteral("Не удалось сохранить ведомость"));
    }

    audit(QStringLiteral("Сохранение ведомости"),
          QStringLiteral("Занятие %1 от %2, отмечено %3, отсутствуют %4")
              .arg(lessonId)
              .arg(lesson->date.toString(QStringLiteral("dd.MM.yyyy")))
              .arg(cleaned.size())
              .arg(absentCount));
    return OperationResult::success(QStringLiteral("Ведомость сохранена"));
}

} // namespace attendance
