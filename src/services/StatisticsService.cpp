#include "services/StatisticsService.h"

#include "validation/InputValidator.h"

namespace attendance {

StatisticsService::StatisticsService(AttendanceRepository &attendance, LessonRepository &lessons,
                                     GroupRepository &groups, AuditRepository &audit,
                                     SessionContext &session)
    : ServiceBase(session, audit)
    , m_attendance(attendance)
    , m_lessons(lessons)
    , m_groups(groups)
{
}

double StatisticsService::attendancePercent(const StudentStatistics &row)
{
    const int considered = row.totalMarks - row.excused;
    if (considered <= 0) {
        return 100.0;
    }
    return 100.0 * static_cast<double>(row.present + row.late) / static_cast<double>(considered);
}

OperationResult StatisticsService::build(const StatisticsRequest &request, StatisticsReport *report) const
{
    const OperationResult permission = checkPermission(Permission::ViewStatistics);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Group> group = m_groups.findById(request.groupId);
    if (!group) {
        return OperationResult::failure(QStringLiteral("Выберите группу"), QStringLiteral("group"));
    }

    StatisticsReport result;
    result.groupCode = group->code;

    ValidationResult check = InputValidator::parseDate(request.fromText, QStringLiteral("С"), &result.from);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("from"));
    }
    check = InputValidator::parseDate(request.toText, QStringLiteral("По"), &result.to);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("to"));
    }
    check = InputValidator::validateDateRange(result.from, result.to);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("to"));
    }
    check = InputValidator::parseBoundedInt(request.thresholdText, 0, 100, QStringLiteral("Порог, %"),
                                            &result.threshold);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("threshold"));
    }

    result.lessonsCount = m_lessons.countInPeriod(request.groupId, request.disciplineId, result.from, result.to);
    result.rows = m_attendance.aggregateByStudent(request.groupId, request.disciplineId, result.from, result.to);

    double percentSum = 0.0;
    int studentsWithMarks = 0;
    for (StudentStatistics &row : result.rows) {
        row.attendancePercent = attendancePercent(row);
        row.belowThreshold = row.totalMarks > 0 && row.attendancePercent < result.threshold;
        if (row.totalMarks > 0) {
            percentSum += row.attendancePercent;
            ++studentsWithMarks;
        }
        if (row.belowThreshold) {
            ++result.belowThresholdCount;
        }
        result.missedHours += row.absent * kAcademicHoursPerPair;
    }
    result.averagePercent = studentsWithMarks > 0 ? percentSum / studentsWithMarks : 0.0;

    *report = result;
    return OperationResult::success(QStringLiteral("Отчёт сформирован"));
}

} // namespace attendance
