#pragma once

#include "core/Entities.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "services/ServiceBase.h"

#include <QVector>

namespace attendance {

struct StatisticsRequest {
    qint64 groupId = 0;
    qint64 disciplineId = 0;   // 0 — все дисциплины
    QString fromText;
    QString toText;
    QString thresholdText;     // минимально допустимый процент посещаемости
};

struct StatisticsReport {
    QString groupCode;
    QDate from;
    QDate to;
    int threshold = 0;
    int lessonsCount = 0;
    double averagePercent = 0.0;
    int belowThresholdCount = 0;
    int missedHours = 0;       // академические часы без уважительной причины
    QVector<StudentStatistics> rows;
};

class StatisticsService : public ServiceBase
{
public:
    static constexpr int kAcademicHoursPerPair = 2;

    StatisticsService(AttendanceRepository &attendance, LessonRepository &lessons, GroupRepository &groups,
                      AuditRepository &audit, SessionContext &session);

    OperationResult build(const StatisticsRequest &request, StatisticsReport *report) const;

    // Процент посещаемости: (присутствовал + опоздал) / (всего − уважительные) · 100.
    // Пропуски по уважительной причине в знаменатель не входят.
    static double attendancePercent(const StudentStatistics &row);

private:
    AttendanceRepository &m_attendance;
    LessonRepository &m_lessons;
    GroupRepository &m_groups;
};

} // namespace attendance
