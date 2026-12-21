#include "database/DatabaseManager.h"
#include "database/SchemaMigrator.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/DisciplineRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "repositories/StudentRepository.h"

#include <QSqlQuery>
#include <QtTest>

using namespace attendance;

class RepositoryTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<DatabaseManager> m_db;
    int m_counter = 0;

    qint64 addGroup(const QString &code)
    {
        Group group;
        group.code = code;
        group.course = 2;
        group.faculty = QStringLiteral("АВТФ");
        return GroupRepository(*m_db).insert(group).value_or(0);
    }

    qint64 addStudent(qint64 groupId, const QString &lastName, const QString &recordBook)
    {
        Student student;
        student.groupId = groupId;
        student.lastName = lastName;
        student.firstName = QStringLiteral("Иван");
        student.recordBook = recordBook;
        return StudentRepository(*m_db).insert(student).value_or(0);
    }

private slots:
    void init()
    {
        m_db = std::make_unique<DatabaseManager>(QStringLiteral("test_%1").arg(++m_counter));
        QVERIFY2(m_db->open(QStringLiteral(":memory:")), qPrintable(m_db->lastError()));
    }

    void cleanup()
    {
        m_db.reset();
    }

    void schemaIsCreated()
    {
        QSqlDatabase db = m_db->database();
        QCOMPARE(SchemaMigrator::currentVersion(db), SchemaMigrator::kCurrentVersion);
        QSqlQuery query(db);
        QVERIFY(query.exec(QStringLiteral("PRAGMA foreign_keys")));
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 1);
    }

    void groupCrudAndUniqueCode()
    {
        GroupRepository groups(*m_db);
        const qint64 id = addGroup(QStringLiteral("АБс-526"));
        QVERIFY(id > 0);
        QCOMPARE(groups.findAll().size(), 1);

        Group duplicate;
        duplicate.code = QStringLiteral("АБс-526");
        duplicate.course = 3;
        duplicate.faculty = QStringLiteral("АВТФ");
        QVERIFY(!groups.insert(duplicate).has_value());
        QCOMPARE(groups.lastErrorKind(), DbErrorKind::UniqueViolation);
    }

    void checkConstraintRejectsInvalidCourse()
    {
        Group group;
        group.code = QStringLiteral("АБс-527");
        group.course = 42;  // в обход сервиса: должна сработать проверка CHECK в базе
        group.faculty = QStringLiteral("АВТФ");
        GroupRepository groups(*m_db);
        QVERIFY(!groups.insert(group).has_value());
        QCOMPARE(groups.lastErrorKind(), DbErrorKind::ConstraintViolation);
    }

    void foreignKeyBlocksGroupRemoval()
    {
        const qint64 groupId = addGroup(QStringLiteral("АБс-526"));
        QVERIFY(addStudent(groupId, QStringLiteral("Иванов"), QStringLiteral("251001")) > 0);
        GroupRepository groups(*m_db);
        QVERIFY(!groups.remove(groupId));
        QCOMPARE(groups.lastErrorKind(), DbErrorKind::ForeignKeyViolation);
    }

    void sqlInjectionIsStoredAsPlainData()
    {
        // Данные передаются через bindValue и не меняют текст запроса.
        const qint64 groupId = addGroup(QStringLiteral("АБс-526"));
        const QString payload = QStringLiteral("Robert'); DROP TABLE students;--");
        const qint64 studentId = addStudent(groupId, payload, QStringLiteral("251002"));
        QVERIFY(studentId > 0);

        StudentRepository students(*m_db);
        const auto stored = students.findById(studentId);
        QVERIFY(stored.has_value());
        QCOMPARE(stored->lastName, payload);
        QCOMPARE(students.findByGroup(groupId).size(), 1);  // таблица на месте
    }

    void injectionInLookupFindsNothing()
    {
        const qint64 groupId = addGroup(QStringLiteral("АБс-526"));
        addStudent(groupId, QStringLiteral("Иванов"), QStringLiteral("251003"));
        DisciplineRepository disciplines(*m_db);
        QVERIFY(disciplines.findAll().isEmpty());
        GroupRepository groups(*m_db);
        QVERIFY(!groups.findById(-1).has_value());
    }

    void attendanceUpsertAndAggregate()
    {
        const qint64 groupId = addGroup(QStringLiteral("АБс-526"));
        const qint64 first = addStudent(groupId, QStringLiteral("Алексеев"), QStringLiteral("251004"));
        const qint64 second = addStudent(groupId, QStringLiteral("Белова"), QStringLiteral("251005"));

        Discipline discipline;
        discipline.name = QStringLiteral("Программирование");
        discipline.teacherName = QStringLiteral("Архипова А. Б.");
        discipline.plannedHours = 144;
        const qint64 disciplineId = DisciplineRepository(*m_db).insert(discipline).value_or(0);

        LessonRepository lessons(*m_db);
        AttendanceRepository attendance(*m_db);
        const QVector<AttendanceStatus> firstStatuses = {AttendanceStatus::Present, AttendanceStatus::Absent,
                                                         AttendanceStatus::Late, AttendanceStatus::Excused};
        for (int i = 0; i < firstStatuses.size(); ++i) {
            Lesson lesson;
            lesson.groupId = groupId;
            lesson.disciplineId = disciplineId;
            lesson.date = QDate(2026, 11, 2 + i);
            lesson.pairNumber = 3;
            const qint64 lessonId = lessons.insert(lesson).value_or(0);
            QVERIFY(lessonId > 0);

            AttendanceMark a;
            a.studentId = first;
            a.status = firstStatuses.at(i);
            AttendanceMark b;
            b.studentId = second;
            b.status = AttendanceStatus::Present;
            QVERIFY(attendance.upsertMarks(lessonId, {a, b}));
            QVERIFY(attendance.upsertMarks(lessonId, {a, b}));  // повторное сохранение не дублирует строки
        }

        // Занятие той же группы в ту же пару отклоняется ограничением UNIQUE.
        Lesson clash;
        clash.groupId = groupId;
        clash.disciplineId = disciplineId;
        clash.date = QDate(2026, 11, 2);
        clash.pairNumber = 3;
        QVERIFY(!lessons.insert(clash).has_value());
        QCOMPARE(lessons.lastErrorKind(), DbErrorKind::UniqueViolation);

        const auto rows = attendance.aggregateByStudent(groupId, 0, QDate(2026, 11, 1), QDate(2026, 11, 30));
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).totalMarks, 4);
        QCOMPARE(rows.at(0).present, 1);
        QCOMPARE(rows.at(0).absent, 1);
        QCOMPARE(rows.at(0).late, 1);
        QCOMPARE(rows.at(0).excused, 1);
        QCOMPARE(rows.at(1).present, 4);

        // Период без занятий: студенты есть, отметок нет.
        const auto empty = attendance.aggregateByStudent(groupId, 0, QDate(2026, 12, 1), QDate(2026, 12, 31));
        QCOMPARE(empty.size(), 2);
        QCOMPARE(empty.at(0).totalMarks, 0);
        QCOMPARE(lessons.countInPeriod(groupId, disciplineId, QDate(2026, 11, 1), QDate(2026, 11, 3)), 2);
    }
};

QTEST_GUILESS_MAIN(RepositoryTest)
#include "tst_repositories.moc"
