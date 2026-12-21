#include "repositories/GroupRepository.h"

#include <QVariant>

namespace attendance {

namespace {

const QString kSelectGroups = QStringLiteral(
    "SELECT g.id, g.code, g.course, g.faculty, COUNT(s.id) "
    "FROM student_groups g LEFT JOIN students s ON s.group_id = g.id ");

Group readGroup(const QSqlQuery &query)
{
    Group group;
    group.id = query.value(0).toLongLong();
    group.code = query.value(1).toString();
    group.course = query.value(2).toInt();
    group.faculty = query.value(3).toString();
    group.studentCount = query.value(4).toInt();
    return group;
}

} // namespace

GroupRepository::GroupRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

QVector<Group> GroupRepository::findAll() const
{
    QVector<Group> groups;
    QSqlQuery query(db());
    if (!prepare(query, kSelectGroups + QStringLiteral("GROUP BY g.id ORDER BY g.course, g.code"))
        || !execute(query, "GroupRepository::findAll")) {
        return groups;
    }
    while (query.next()) {
        groups.push_back(readGroup(query));
    }
    return groups;
}

std::optional<Group> GroupRepository::findById(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectGroups + QStringLiteral("WHERE g.id = :id GROUP BY g.id"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":id"), id);
    if (!execute(query, "GroupRepository::findById") || !query.next()) {
        return std::nullopt;
    }
    return readGroup(query);
}

std::optional<qint64> GroupRepository::insert(const Group &group) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO student_groups (code, course, faculty) VALUES (:code, :course, :faculty)"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":code"), group.code);
    query.bindValue(QStringLiteral(":course"), group.course);
    query.bindValue(QStringLiteral(":faculty"), notNull(group.faculty));
    if (!execute(query, "GroupRepository::insert")) {
        return std::nullopt;
    }
    return query.lastInsertId().toLongLong();
}

bool GroupRepository::update(const Group &group) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "UPDATE student_groups SET code = :code, course = :course, faculty = :faculty WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":code"), group.code);
    query.bindValue(QStringLiteral(":course"), group.course);
    query.bindValue(QStringLiteral(":faculty"), notNull(group.faculty));
    query.bindValue(QStringLiteral(":id"), group.id);
    return execute(query, "GroupRepository::update") && query.numRowsAffected() == 1;
}

bool GroupRepository::remove(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("DELETE FROM student_groups WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "GroupRepository::remove") && query.numRowsAffected() == 1;
}

} // namespace attendance
