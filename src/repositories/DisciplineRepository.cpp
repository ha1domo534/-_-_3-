#include "repositories/DisciplineRepository.h"

#include <QVariant>

namespace attendance {

namespace {

const QString kSelectDisciplines =
    QStringLiteral("SELECT id, name, teacher_name, planned_hours FROM disciplines ");

Discipline readDiscipline(const QSqlQuery &query)
{
    Discipline discipline;
    discipline.id = query.value(0).toLongLong();
    discipline.name = query.value(1).toString();
    discipline.teacherName = query.value(2).toString();
    discipline.plannedHours = query.value(3).toInt();
    return discipline;
}

} // namespace

DisciplineRepository::DisciplineRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

QVector<Discipline> DisciplineRepository::findAll() const
{
    QVector<Discipline> disciplines;
    QSqlQuery query(db());
    if (!prepare(query, kSelectDisciplines + QStringLiteral("ORDER BY name"))
        || !execute(query, "DisciplineRepository::findAll")) {
        return disciplines;
    }
    while (query.next()) {
        disciplines.push_back(readDiscipline(query));
    }
    return disciplines;
}

std::optional<Discipline> DisciplineRepository::findById(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectDisciplines + QStringLiteral("WHERE id = :id"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":id"), id);
    if (!execute(query, "DisciplineRepository::findById") || !query.next()) {
        return std::nullopt;
    }
    return readDiscipline(query);
}

std::optional<qint64> DisciplineRepository::insert(const Discipline &discipline) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO disciplines (name, teacher_name, planned_hours) "
            "VALUES (:name, :teacher, :hours)"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":name"), discipline.name);
    query.bindValue(QStringLiteral(":teacher"), discipline.teacherName);
    query.bindValue(QStringLiteral(":hours"), discipline.plannedHours);
    if (!execute(query, "DisciplineRepository::insert")) {
        return std::nullopt;
    }
    return query.lastInsertId().toLongLong();
}

bool DisciplineRepository::update(const Discipline &discipline) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "UPDATE disciplines SET name = :name, teacher_name = :teacher, planned_hours = :hours "
            "WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":name"), discipline.name);
    query.bindValue(QStringLiteral(":teacher"), discipline.teacherName);
    query.bindValue(QStringLiteral(":hours"), discipline.plannedHours);
    query.bindValue(QStringLiteral(":id"), discipline.id);
    return execute(query, "DisciplineRepository::update") && query.numRowsAffected() == 1;
}

bool DisciplineRepository::remove(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("DELETE FROM disciplines WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "DisciplineRepository::remove") && query.numRowsAffected() == 1;
}

} // namespace attendance
