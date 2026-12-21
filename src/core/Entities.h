#pragma once

#include "core/Enums.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QString>

namespace attendance {

struct Group {
    qint64 id = 0;
    QString code;            // например, «АБс-526»
    int course = 1;
    QString faculty;         // «АВТФ»
    int studentCount = 0;    // вычисляемое поле, в таблице не хранится
};

struct Student {
    qint64 id = 0;
    qint64 groupId = 0;
    QString lastName;
    QString firstName;
    QString middleName;      // может быть пустым
    QString recordBook;      // номер зачётной книжки
    QString groupCode;       // вычисляемое поле

    QString fullName() const;   // «Иванов Иван Иванович»
    QString shortName() const;  // «Иванов И. И.»
};

struct Discipline {
    qint64 id = 0;
    QString name;
    QString teacherName;     // «Архипова А. Б.»
    int plannedHours = 0;
};

struct Lesson {
    qint64 id = 0;
    qint64 groupId = 0;
    qint64 disciplineId = 0;
    QDate date;
    int pairNumber = 1;
    LessonType type = LessonType::Lecture;
    QString topic;
};

struct AttendanceMark {
    qint64 studentId = 0;
    QString studentName;
    QString recordBook;
    AttendanceStatus status = AttendanceStatus::Present;
    QString note;
};

struct User {
    qint64 id = 0;
    QString login;
    QString fullName;
    UserRole role = UserRole::Teacher;
    QByteArray passwordHash;
    QByteArray passwordSalt;
    int failedAttempts = 0;
    QDateTime lockedUntil;   // невалидное значение означает отсутствие блокировки
};

struct AuditEntry {
    qint64 id = 0;
    QString userLogin;
    QString action;
    QString details;
    QDateTime createdAt;
};

struct StudentStatistics {
    qint64 studentId = 0;
    QString studentName;
    QString recordBook;
    int totalMarks = 0;
    int present = 0;
    int late = 0;
    int absent = 0;
    int excused = 0;
    double attendancePercent = 100.0;
    bool belowThreshold = false;
};

} // namespace attendance
