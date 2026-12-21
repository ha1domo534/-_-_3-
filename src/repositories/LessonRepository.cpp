#include "repositories/LessonRepository.h"

#include <QVariant>

namespace attendance {

namespace {

const QString kSelectLessons = QStringLiteral(
    "SELECT id, group_id, discipline_id, lesson_date, pair_number, lesson_type, topic FROM lessons ");

Lesson readLesson(const QSqlQuery &query)
{
    Lesson lesson;
    lesson.id = query.value(0).toLongLong();
    lesson.groupId = query.value(1).toLongLong();
    lesson.disciplineId = query.value(2).toLongLong();
    lesson.date = QDate::fromString(query.value(3).toString(), Qt::ISODate);
    lesson.pairNumber = query.value(4).toInt();
    lesson.type = lessonTypeFromDb(query.value(5).toString()).value_or(LessonType::Lecture);
    lesson.topic = query.value(6).toString();
    return lesson;
}

} // namespace

LessonRepository::LessonRepository(DatabaseManager &database)
    : RepositoryBase(database)
{
}

QVector<Lesson> LessonRepository::findByGroupAndDiscipline(qint64 groupId, qint64 disciplineId) const
{
    QVector<Lesson> lessons;
    QSqlQuery query(db());
    if (!prepare(query, kSelectLessons + QStringLiteral(
            "WHERE group_id = :groupId AND discipline_id = :disciplineId "
            "ORDER BY lesson_date DESC, pair_number DESC"))) {
        return lessons;
    }
    query.bindValue(QStringLiteral(":groupId"), groupId);
    query.bindValue(QStringLiteral(":disciplineId"), disciplineId);
    if (!execute(query, "LessonRepository::findByGroupAndDiscipline")) {
        return lessons;
    }
    while (query.next()) {
        lessons.push_back(readLesson(query));
    }
    return lessons;
}

std::optional<Lesson> LessonRepository::findById(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, kSelectLessons + QStringLiteral("WHERE id = :id"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":id"), id);
    if (!execute(query, "LessonRepository::findById") || !query.next()) {
        return std::nullopt;
    }
    return readLesson(query);
}

std::optional<qint64> LessonRepository::insert(const Lesson &lesson) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "INSERT INTO lessons (group_id, discipline_id, lesson_date, pair_number, lesson_type, topic) "
            "VALUES (:groupId, :disciplineId, :date, :pair, :type, :topic)"))) {
        return std::nullopt;
    }
    query.bindValue(QStringLiteral(":groupId"), lesson.groupId);
    query.bindValue(QStringLiteral(":disciplineId"), lesson.disciplineId);
    query.bindValue(QStringLiteral(":date"), lesson.date.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":pair"), lesson.pairNumber);
    query.bindValue(QStringLiteral(":type"), toDbValue(lesson.type));
    query.bindValue(QStringLiteral(":topic"), notNull(lesson.topic));
    if (!execute(query, "LessonRepository::insert")) {
        return std::nullopt;
    }
    return query.lastInsertId().toLongLong();
}

bool LessonRepository::remove(qint64 id) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral("DELETE FROM lessons WHERE id = :id"))) {
        return false;
    }
    query.bindValue(QStringLiteral(":id"), id);
    return execute(query, "LessonRepository::remove") && query.numRowsAffected() == 1;
}

int LessonRepository::countInPeriod(qint64 groupId, qint64 disciplineId, const QDate &from,
                                    const QDate &to) const
{
    QSqlQuery query(db());
    if (!prepare(query, QStringLiteral(
            "SELECT COUNT(*) FROM lessons WHERE group_id = :groupId "
            "AND (:disciplineAll = 1 OR discipline_id = :disciplineId) "
            "AND lesson_date BETWEEN :from AND :to"))) {
        return 0;
    }
    query.bindValue(QStringLiteral(":groupId"), groupId);
    query.bindValue(QStringLiteral(":disciplineAll"), disciplineId == 0 ? 1 : 0);
    query.bindValue(QStringLiteral(":disciplineId"), disciplineId);
    query.bindValue(QStringLiteral(":from"), from.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":to"), to.toString(Qt::ISODate));
    if (!execute(query, "LessonRepository::countInPeriod") || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

} // namespace attendance
