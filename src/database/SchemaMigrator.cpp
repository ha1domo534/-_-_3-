#include "database/SchemaMigrator.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

#include <vector>

namespace attendance {

namespace {

struct Migration {
    int version;
    QStringList statements;
};

const std::vector<Migration> &migrations()
{
    static const std::vector<Migration> kMigrations = {
        {1, {
            QStringLiteral(
                "CREATE TABLE users ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " login TEXT NOT NULL UNIQUE CHECK (length(login) BETWEEN 3 AND 32),"
                " full_name TEXT NOT NULL CHECK (length(full_name) BETWEEN 2 AND 100),"
                " role TEXT NOT NULL CHECK (role IN ('admin', 'teacher')),"
                " password_hash BLOB NOT NULL,"
                " password_salt BLOB NOT NULL,"
                " failed_attempts INTEGER NOT NULL DEFAULT 0 CHECK (failed_attempts >= 0),"
                " locked_until TEXT,"
                " created_at TEXT NOT NULL DEFAULT (datetime('now', 'localtime')))"),

            QStringLiteral(
                "CREATE TABLE student_groups ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " code TEXT NOT NULL UNIQUE CHECK (length(code) BETWEEN 4 AND 12),"
                " course INTEGER NOT NULL CHECK (course BETWEEN 1 AND 6),"
                " faculty TEXT NOT NULL DEFAULT 'АВТФ' CHECK (length(faculty) <= 20))"),

            QStringLiteral(
                "CREATE TABLE students ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " group_id INTEGER NOT NULL REFERENCES student_groups(id) ON DELETE RESTRICT,"
                " last_name TEXT NOT NULL CHECK (length(last_name) BETWEEN 2 AND 50),"
                " first_name TEXT NOT NULL CHECK (length(first_name) BETWEEN 2 AND 50),"
                " middle_name TEXT NOT NULL DEFAULT '' CHECK (length(middle_name) <= 50),"
                " record_book TEXT NOT NULL UNIQUE CHECK (length(record_book) BETWEEN 6 AND 8))"),

            QStringLiteral("CREATE INDEX idx_students_group ON students(group_id)"),

            QStringLiteral(
                "CREATE TABLE disciplines ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " name TEXT NOT NULL UNIQUE CHECK (length(name) BETWEEN 2 AND 100),"
                " teacher_name TEXT NOT NULL CHECK (length(teacher_name) BETWEEN 2 AND 50),"
                " planned_hours INTEGER NOT NULL CHECK (planned_hours BETWEEN 1 AND 500))"),

            QStringLiteral(
                "CREATE TABLE lessons ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " group_id INTEGER NOT NULL REFERENCES student_groups(id) ON DELETE RESTRICT,"
                " discipline_id INTEGER NOT NULL REFERENCES disciplines(id) ON DELETE RESTRICT,"
                " lesson_date TEXT NOT NULL"
                "   CHECK (lesson_date GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]'),"
                " pair_number INTEGER NOT NULL CHECK (pair_number BETWEEN 1 AND 7),"
                " lesson_type TEXT NOT NULL CHECK (lesson_type IN ('lecture', 'practice', 'lab')),"
                " topic TEXT NOT NULL DEFAULT '' CHECK (length(topic) <= 200),"
                " UNIQUE (group_id, lesson_date, pair_number))"),

            QStringLiteral(
                "CREATE INDEX idx_lessons_group_discipline"
                " ON lessons(group_id, discipline_id, lesson_date)"),

            QStringLiteral(
                "CREATE TABLE attendance ("
                " lesson_id INTEGER NOT NULL REFERENCES lessons(id) ON DELETE CASCADE,"
                " student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,"
                " status TEXT NOT NULL CHECK (status IN ('present', 'late', 'absent', 'excused')),"
                " note TEXT NOT NULL DEFAULT '' CHECK (length(note) <= 100),"
                " updated_at TEXT NOT NULL DEFAULT (datetime('now', 'localtime')),"
                " PRIMARY KEY (lesson_id, student_id))"),

            QStringLiteral("CREATE INDEX idx_attendance_student ON attendance(student_id)"),

            QStringLiteral(
                "CREATE TABLE audit_log ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " user_id INTEGER REFERENCES users(id) ON DELETE SET NULL,"
                " user_login TEXT NOT NULL DEFAULT '',"
                " action TEXT NOT NULL CHECK (length(action) <= 60),"
                " details TEXT NOT NULL DEFAULT '' CHECK (length(details) <= 300),"
                " created_at TEXT NOT NULL DEFAULT (datetime('now', 'localtime')))"),

            QStringLiteral("CREATE INDEX idx_audit_created ON audit_log(created_at)"),
        }},
    };
    return kMigrations;
}

bool execStatement(QSqlDatabase &db, const QString &sql, QString *error)
{
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        if (error != nullptr) {
            *error = query.lastError().text();
        }
        return false;
    }
    return true;
}

} // namespace

int SchemaMigrator::currentVersion(QSqlDatabase &db)
{
    QSqlQuery query(db);
    if (query.exec(QStringLiteral("PRAGMA user_version")) && query.next()) {
        return query.value(0).toInt();
    }
    return -1;
}

bool SchemaMigrator::migrate(QSqlDatabase &db, QString *error)
{
    const int version = currentVersion(db);
    if (version < 0) {
        if (error != nullptr) {
            *error = QStringLiteral("Не удалось прочитать версию схемы");
        }
        return false;
    }
    if (version > kCurrentVersion) {
        if (error != nullptr) {
            *error = QStringLiteral("База данных создана более новой версией программы");
        }
        return false;
    }

    for (const Migration &migration : migrations()) {
        if (migration.version <= version) {
            continue;
        }
        if (!db.transaction()) {
            if (error != nullptr) {
                *error = db.lastError().text();
            }
            return false;
        }
        for (const QString &statement : migration.statements) {
            if (!execStatement(db, statement, error)) {
                db.rollback();
                return false;
            }
        }
        // Номер версии — целое число из кода программы, не пользовательский ввод.
        if (!execStatement(db, QStringLiteral("PRAGMA user_version = %1").arg(migration.version), error)) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            if (error != nullptr) {
                *error = db.lastError().text();
            }
            db.rollback();
            return false;
        }
    }
    return true;
}

} // namespace attendance
