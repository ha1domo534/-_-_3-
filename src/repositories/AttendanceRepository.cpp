#include "repositories/AttendanceRepository.h"

#include <QVariant>

namespace attendance {

AttendanceRepository::AttendanceRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

QVector<AttendanceMark> AttendanceRepository::findSheet(qint64 lessonId, qint64 groupId,
                                                       bool *hasSavedMarks) const
{
    QVector<AttendanceMark> marks;
    if (hasSavedMarks != nullptr) {
        *hasSavedMarks = false;
    }

    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "SELECT s.id, s.last_name, s.first_name, s.middle_name, s.record_book, a.status, a.note "
            "FROM students s "
            "LEFT JOIN attendance a ON a.student_id = s.id AND a.lesson_id = :lessonId "
            "WHERE s.group_id = :groupId "
            "ORDER BY s.last_name, s.first_name, s.middle_name"))) {
        return marks;
    }
    query.bindValue(QStringLiteral(":lessonId"), lessonId);
    query.bindValue(QStringLiteral(":groupId"), groupId);
    if (!execute(query, "AttendanceRepository::findSheet")) {
        return marks;
    }

    while (query.next()) {
        Student student;
        student.lastName = query.value(1).toString();
        student.firstName = query.value(2).toString();
        student.middleName = query.value(3).toString();

        AttendanceMark mark;
        mark.studentId = query.value(0).toLongLong();
        mark.studentName = student.fullName();
        mark.recordBook = query.value(4).toString();
        if (!query.value(5).isNull()) {
            mark.status = attendanceStatusFromDb(query.value(5).toString()).value_or(AttendanceStatus::Present);
            mark.note = query.value(6).toString();
            if (hasSavedMarks != nullptr) {
                *hasSavedMarks = true;
            }
        }
        marks.push_back(mark);
    }
    return marks;
}

bool AttendanceRepository::upsertMarks(qint64 lessonId, const QVector<AttendanceMark> &marks) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO attendance (lesson_id, student_id, status, note) "
            "VALUES (:lessonId, :studentId, :status, :note) "
            "ON CONFLICT (lesson_id, student_id) DO UPDATE SET "
            "status = excluded.status, note = excluded.note, "
            "updated_at = datetime('now', 'localtime')"))) {
        return false;
    }
    for (const AttendanceMark &mark : marks) {
        query.bindValue(QStringLiteral(":lessonId"), lessonId);
        query.bindValue(QStringLiteral(":studentId"), mark.studentId);
        query.bindValue(QStringLiteral(":status"), toDbValue(mark.status));
        query.bindValue(QStringLiteral(":note"), notNull(mark.note));
        if (!execute(query, "AttendanceRepository::upsertMarks")) {
            return false;
        }
    }
    return true;
}

QVector<StudentStatistics> AttendanceRepository::aggregateByStudent(qint64 groupId, qint64 disciplineId,
                                                                   const QDate &from, const QDate &to) const
{
    QVector<StudentStatistics> rows;
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "SELECT s.id, s.last_name, s.first_name, s.middle_name, s.record_book, "
            " COUNT(f.status), "
            " COALESCE(SUM(CASE WHEN f.status = 'present' THEN 1 ELSE 0 END), 0), "
            " COALESCE(SUM(CASE WHEN f.status = 'late' THEN 1 ELSE 0 END), 0), "
            " COALESCE(SUM(CASE WHEN f.status = 'absent' THEN 1 ELSE 0 END), 0), "
            " COALESCE(SUM(CASE WHEN f.status = 'excused' THEN 1 ELSE 0 END), 0) "
            "FROM students s "
            "LEFT JOIN ("
            " SELECT a.student_id, a.status FROM attendance a "
            " JOIN lessons l ON l.id = a.lesson_id "
            " WHERE l.group_id = :lessonGroupId "
            " AND (:disciplineAll = 1 OR l.discipline_id = :disciplineId) "
            " AND l.lesson_date BETWEEN :from AND :to"
            ") f ON f.student_id = s.id "
            "WHERE s.group_id = :groupId "
            "GROUP BY s.id "
            "ORDER BY s.last_name, s.first_name, s.middle_name"))) {
        return rows;
    }
    query.bindValue(QStringLiteral(":lessonGroupId"), groupId);
    query.bindValue(QStringLiteral(":disciplineAll"), disciplineId == 0 ? 1 : 0);
    query.bindValue(QStringLiteral(":disciplineId"), disciplineId);
    query.bindValue(QStringLiteral(":from"), from.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":to"), to.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":groupId"), groupId);
    if (!execute(query, "AttendanceRepository::aggregateByStudent")) {
        return rows;
    }

    while (query.next()) {
        Student student;
        student.lastName = query.value(1).toString();
        student.firstName = query.value(2).toString();
        student.middleName = query.value(3).toString();

        StudentStatistics row;
        row.studentId = query.value(0).toLongLong();
        row.studentName = student.fullName();
        row.recordBook = query.value(4).toString();
        row.totalMarks = query.value(5).toInt();
        row.present = query.value(6).toInt();
        row.late = query.value(7).toInt();
        row.absent = query.value(8).toInt();
        row.excused = query.value(9).toInt();
        rows.push_back(row);
    }
    return rows;
}

} // namespace attendance
