#include "repositories/StudentRepository.h"

#include <QVariant>

namespace attendance {

namespace {

const QString kSelectStudents = QStringLiteral(
    "SELECT s.id, s.group_id, s.last_name, s.first_name, s.middle_name, s.record_book, g.code "
    "FROM students s JOIN student_groups g ON g.id = s.group_id ");

const QString kOrderStudents = QStringLiteral(" ORDER BY s.last_name, s.first_name, s.middle_name");

Student readStudent(const QSqlQuery &query)
{
    Student student;
    student.id = query.value(0).toLongLong();
    student.groupId = query.value(1).toLongLong();
    student.lastName = query.value(2).toString();
    student.firstName = query.value(3).toString();
    student.middleName = query.value(4).toString();
    student.recordBook = query.value(5).toString();
    student.groupCode = query.value(6).toString();
    return student;
}

} // namespace

StudentRepository::StudentRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

QVector<Student> StudentRepository::findByGroup(qint64 groupId) const
{
    QVector<Student> students;
    QSqlQuery query(db());
    const QString filter = groupId > 0 ? QStringLiteral("WHERE s.group_id = :groupId") : QString();
    if (!prepare(query, kSelectStudents + filter + kOrderStudents)) {
        return students;
    }
    if (groupId > 0) {
        query.bindValue(QStringLiteral(":groupId"), groupId);
    }
    if (!execute(query, "StudentRepository::findByGroup")) {
        return students;
    }
    while (query.next()) {
        students.push_back(readStudent(query));
    }
    return students;
}

std::optional<Student> StudentRepository::findById(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectStudents + QStringLiteral("WHERE s.id = :id"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":id"), id);
    if (!execute(query, "StudentRepository::findById") || !query.next()) {
        return std::nullopt;
    }
    return readStudent(query);
}

std::optional<qint64> StudentRepository::insert(const Student &student) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO students (group_id, last_name, first_name, middle_name, record_book) "
            "VALUES (:groupId, :lastName, :firstName, :middleName, :recordBook)"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":groupId"), student.groupId);
    query.bindValue(QStringLiteral(":lastName"), student.lastName);
    query.bindValue(QStringLiteral(":firstName"), student.firstName);
    query.bindValue(QStringLiteral(":middleName"), notNull(student.middleName));
    query.bindValue(QStringLiteral(":recordBook"), student.recordBook);
    if (!execute(query, "StudentRepository::insert")) {
        return std::nullopt;
    }
    return query.lastInsertId().toLongLong();
}

bool StudentRepository::update(const Student &student) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "UPDATE students SET group_id = :groupId, last_name = :lastName, first_name = :firstName, "
            "middle_name = :middleName, record_book = :recordBook WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":groupId"), student.groupId);
    query.bindValue(QStringLiteral(":lastName"), student.lastName);
    query.bindValue(QStringLiteral(":firstName"), student.firstName);
    query.bindValue(QStringLiteral(":middleName"), notNull(student.middleName));
    query.bindValue(QStringLiteral(":recordBook"), student.recordBook);
    query.bindValue(QStringLiteral(":id"), student.id);
    return execute(query, "StudentRepository::update") && query.numRowsAffected() == 1;
}

bool StudentRepository::remove(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("DELETE FROM students WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "StudentRepository::remove") && query.numRowsAffected() == 1;
}

} // namespace attendance
