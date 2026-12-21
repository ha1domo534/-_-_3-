#include "core/Enums.h"

#include <array>

namespace attendance {

QString toDbValue(AttendanceStatus status)
{
    switch (status) {
    case AttendanceStatus::Present: return QStringLiteral("present");
    case AttendanceStatus::Late:    return QStringLiteral("late");
    case AttendanceStatus::Absent:  return QStringLiteral("absent");
    case AttendanceStatus::Excused: return QStringLiteral("excused");
    }
    return {};
}

QString toDbValue(LessonType type)
{
    switch (type) {
    case LessonType::Lecture:    return QStringLiteral("lecture");
    case LessonType::Practice:   return QStringLiteral("practice");
    case LessonType::Laboratory: return QStringLiteral("lab");
    }
    return {};
}

QString toDbValue(UserRole role)
{
    switch (role) {
    case UserRole::Administrator: return QStringLiteral("admin");
    case UserRole::Teacher:       return QStringLiteral("teacher");
    }
    return {};
}

std::optional<AttendanceStatus> attendanceStatusFromDb(const QString &value)
{
    for (auto status : {AttendanceStatus::Present, AttendanceStatus::Late,
                        AttendanceStatus::Absent, AttendanceStatus::Excused}) {
        if (toDbValue(status) == value) {
            return status;
        }
    }
    return std::nullopt;
}

std::optional<LessonType> lessonTypeFromDb(const QString &value)
{
    for (auto type : {LessonType::Lecture, LessonType::Practice, LessonType::Laboratory}) {
        if (toDbValue(type) == value) {
            return type;
        }
    }
    return std::nullopt;
}

std::optional<UserRole> userRoleFromDb(const QString &value)
{
    for (auto role : {UserRole::Administrator, UserRole::Teacher}) {
        if (toDbValue(role) == value) {
            return role;
        }
    }
    return std::nullopt;
}

QString displayTitle(AttendanceStatus status)
{
    switch (status) {
    case AttendanceStatus::Present: return QStringLiteral("Присутствовал");
    case AttendanceStatus::Late:    return QStringLiteral("Опоздал");
    case AttendanceStatus::Absent:  return QStringLiteral("Отсутствовал");
    case AttendanceStatus::Excused: return QStringLiteral("Уважительная причина");
    }
    return {};
}

QString displayTitle(LessonType type)
{
    switch (type) {
    case LessonType::Lecture:    return QStringLiteral("Лекция");
    case LessonType::Practice:   return QStringLiteral("Практика");
    case LessonType::Laboratory: return QStringLiteral("Лабораторная");
    }
    return {};
}

QString displayTitle(UserRole role)
{
    switch (role) {
    case UserRole::Administrator: return QStringLiteral("Администратор");
    case UserRole::Teacher:       return QStringLiteral("Преподаватель");
    }
    return {};
}

bool isAttended(AttendanceStatus status)
{
    return status == AttendanceStatus::Present || status == AttendanceStatus::Late;
}

QString pairTimeRange(int pairNumber)
{
    static const std::array<const char *, 7> kPairTimes = {
        "08:30–10:00", "10:10–11:40", "11:50–13:20", "14:00–15:30",
        "15:40–17:10", "17:20–18:50", "19:00–20:30"};

    if (pairNumber < 1 || pairNumber > static_cast<int>(kPairTimes.size())) {
        return {};
    }
    return QString::fromUtf8(kPairTimes[static_cast<std::size_t>(pairNumber - 1)]);
}

} // namespace attendance
