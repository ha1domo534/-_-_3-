#pragma once

#include <QString>

#include <optional>

namespace attendance {

// Отметка студента на занятии.
enum class AttendanceStatus {
    Present,  // присутствовал
    Late,     // опоздал
    Absent,   // отсутствовал без уважительной причины
    Excused   // отсутствовал по уважительной причине
};

// Вид учебного занятия.
enum class LessonType {
    Lecture,
    Practice,
    Laboratory
};

// Роль пользователя системы.
enum class UserRole {
    Administrator,  // сотрудник деканата: ведёт справочники и учётные записи
    Teacher         // преподаватель: отмечает посещаемость и смотрит статистику
};

QString toDbValue(AttendanceStatus status);
QString toDbValue(LessonType type);
QString toDbValue(UserRole role);

std::optional<AttendanceStatus> attendanceStatusFromDb(const QString &value);
std::optional<LessonType> lessonTypeFromDb(const QString &value);
std::optional<UserRole> userRoleFromDb(const QString &value);

QString displayTitle(AttendanceStatus status);
QString displayTitle(LessonType type);
QString displayTitle(UserRole role);

// Присутствие и опоздание засчитываются как посещение занятия.
bool isAttended(AttendanceStatus status);

// Время начала и окончания пары по расписанию звонков НГТУ.
QString pairTimeRange(int pairNumber);

} // namespace attendance
