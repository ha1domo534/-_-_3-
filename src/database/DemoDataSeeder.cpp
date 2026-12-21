#include "database/DemoDataSeeder.h"

#include "database/DatabaseManager.h"
#include "database/TransactionGuard.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/DisciplineRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "repositories/StudentRepository.h"

#include <QRandomGenerator>
#include <QVector>

#include <array>

namespace attendance {

namespace {

struct DemoGroup {
    const char *code;
    int course;
    QVector<std::array<const char *, 3>> students;
};

struct ScheduleSlot {
    int dayOfWeek;      // 1 — понедельник
    int pairNumber;
    int disciplineIndex;
    LessonType type;
};

const QVector<DemoGroup> &demoGroups()
{
    static const QVector<DemoGroup> kGroups = {
        {"АБс-526", 2, {
            {"Лебедев", "Матвей", "Евгеньевич"},
            {"Алексеев", "Максим", "Игоревич"},
            {"Белова", "Дарья", "Сергеевна"},
            {"Воронцов", "Артём", "Дмитриевич"},
            {"Гаврилова", "Полина", "Олеговна"},
            {"Денисов", "Кирилл", "Андреевич"},
            {"Ефимова", "Анастасия", "Викторовна"},
            {"Журавлёв", "Никита", "Павлович"},
            {"Зайцева", "Валерия", "Михайловна"},
            {"Ильин", "Егор", "Александрович"},
            {"Ковалёва", "Софья", "Романовна"},
            {"Кучаева", "Яна", "Вадимовна"},
            {"Морозова", "Алина", "Денисовна"},
            {"Никитин", "Тимофей", "Сергеевич"},
            {"Орлова", "Вероника", "Игоревна"},
        }},
        {"АБс-527", 2, {
            {"Павлов", "Даниил", "Константинович"},
            {"Романова", "Ксения", "Алексеевна"},
            {"Савельев", "Глеб", "Витальевич"},
            {"Тарасова", "Елизавета", "Андреевна"},
            {"Устинов", "Арсений", "Олегович"},
            {"Фёдорова", "Мария", "Николаевна"},
            {"Хабибуллин", "Руслан", "Ринатович"},
            {"Цветкова", "Ульяна", "Сергеевна"},
            {"Шестаков", "Иван", "Дмитриевич"},
            {"Яковлева", "Виктория", "Павловна"},
        }},
        {"АВТ-518", 2, {
            {"Антонов", "Роман", "Евгеньевич"},
            {"Борисова", "Екатерина", "Ильинична"},
            {"Григорьев", "Святослав", "Андреевич"},
            {"Дмитриева", "Алёна", "Вадимовна"},
            {"Егоров", "Михаил", "Сергеевич"},
            {"Козлова", "Таисия", "Артёмовна"},
            {"Миронов", "Лев", "Александрович"},
            {"Соколова", "Арина", "Олеговна"},
        }},
    };
    return kGroups;
}

struct DemoDiscipline {
    const char *name;
    const char *teacher;
    int hours;
};

const std::array<DemoDiscipline, 6> kDisciplines = {{
    {"Программирование", "Архипова А. Б.", 144},
    {"Математический анализ", "Шелепова Т. В.", 108},
    {"Физика", "Дьяченко В. Ю.", 108},
    {"Основы информационной безопасности", "Иванов А. В.", 72},
    {"Дискретная математика", "Ступаков И. М.", 72},
    {"Иностранный язык", "Полякова Е. С.", 68},
}};

const QVector<ScheduleSlot> &weeklySchedule()
{
    static const QVector<ScheduleSlot> kSlots = {
        {1, 2, 1, LessonType::Lecture},
        {1, 3, 2, LessonType::Practice},
        {2, 3, 0, LessonType::Lecture},
        {2, 4, 3, LessonType::Lecture},
        {3, 1, 1, LessonType::Practice},
        {3, 2, 5, LessonType::Practice},
        {4, 4, 0, LessonType::Laboratory},
        {4, 5, 4, LessonType::Practice},
        {5, 2, 2, LessonType::Laboratory},
        {5, 3, 3, LessonType::Practice},
    };
    return kSlots;
}

const std::array<const char *, 6> kProgrammingTopics = {
    "Классы и объекты", "Наследование и полиморфизм", "Шаблоны функций и классов",
    "Контейнеры стандартной библиотеки", "Обработка исключений", "Работа с файлами",
};

AttendanceStatus randomStatus(QRandomGenerator &random, double diligence)
{
    const double roll = random.generateDouble();
    if (roll < diligence) {
        return AttendanceStatus::Present;
    }
    if (roll < diligence + 0.04) {
        return AttendanceStatus::Late;
    }
    if (roll < diligence + 0.07) {
        return AttendanceStatus::Excused;
    }
    return AttendanceStatus::Absent;
}

} // namespace

DemoDataSeeder::DemoDataSeeder(DatabaseManager &database)
    : m_database(database)
{
}

bool DemoDataSeeder::isRequested()
{
    return qgetenv("ATTENDANCE_DEMO_DATA") == "1";
}

bool DemoDataSeeder::seedIfEmpty(const QDate &semesterStart, const QDate &lastDay, QString *error)
{
    GroupRepository groups(m_database);
    if (!groups.findAll().isEmpty()) {
        return true;
    }

    StudentRepository students(m_database);
    DisciplineRepository disciplines(m_database);
    LessonRepository lessons(m_database);
    AttendanceRepository attendance(m_database);

    auto fail = [error](const QString &message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    };

    TransactionGuard transaction(m_database.database());
    if (!transaction.isActive()) {
        return fail(QStringLiteral("Не удалось начать транзакцию"));
    }

    QVector<qint64> disciplineIds;
    for (const DemoDiscipline &item : kDisciplines) {
        Discipline discipline;
        discipline.name = QString::fromUtf8(item.name);
        discipline.teacherName = QString::fromUtf8(item.teacher);
        discipline.plannedHours = item.hours;
        const auto id = disciplines.insert(discipline);
        if (!id) {
            return fail(QStringLiteral("Не удалось добавить дисциплину"));
        }
        disciplineIds.push_back(*id);
    }

    QRandomGenerator random(2026);
    int recordBookCounter = 0;

    for (const DemoGroup &demoGroup : demoGroups()) {
        Group group;
        group.code = QString::fromUtf8(demoGroup.code);
        group.course = demoGroup.course;
        group.faculty = QStringLiteral("АВТФ");
        const auto groupId = groups.insert(group);
        if (!groupId) {
            return fail(QStringLiteral("Не удалось добавить группу"));
        }

        QVector<qint64> studentIds;
        QVector<double> diligence;
        for (const auto &names : demoGroup.students) {
            Student student;
            student.groupId = *groupId;
            student.lastName = QString::fromUtf8(names[0]);
            student.firstName = QString::fromUtf8(names[1]);
            student.middleName = QString::fromUtf8(names[2]);
            student.recordBook = QStringLiteral("25%1").arg(1001 + recordBookCounter++, 4, 10, QLatin1Char('0'));
            const auto studentId = students.insert(student);
            if (!studentId) {
                return fail(QStringLiteral("Не удалось добавить студента"));
            }
            studentIds.push_back(*studentId);
            // Несколько студентов посещают занятия заметно хуже остальных.
            const bool weak = random.bounded(100) < 20;
            diligence.push_back(weak ? 0.55 + random.generateDouble() * 0.15
                                     : 0.86 + random.generateDouble() * 0.12);
        }

        int topicIndex = 0;
        for (QDate day = semesterStart; day <= lastDay; day = day.addDays(1)) {
            for (const ScheduleSlot &slot : weeklySchedule()) {
                if (slot.dayOfWeek != day.dayOfWeek()) {
                    continue;
                }
                Lesson lesson;
                lesson.groupId = *groupId;
                lesson.disciplineId = disciplineIds.at(slot.disciplineIndex);
                lesson.date = day;
                lesson.pairNumber = slot.pairNumber;
                lesson.type = slot.type;
                if (slot.disciplineIndex == 0) {
                    lesson.topic = QString::fromUtf8(
                        kProgrammingTopics[static_cast<std::size_t>(topicIndex++ / 2) % kProgrammingTopics.size()]);
                }
                const auto lessonId = lessons.insert(lesson);
                if (!lessonId) {
                    return fail(QStringLiteral("Не удалось добавить занятие"));
                }

                QVector<AttendanceMark> marks;
                for (int i = 0; i < studentIds.size(); ++i) {
                    AttendanceMark mark;
                    mark.studentId = studentIds.at(i);
                    mark.status = randomStatus(random, diligence.at(i));
                    if (mark.status == AttendanceStatus::Excused) {
                        mark.note = QStringLiteral("Справка");
                    }
                    marks.push_back(mark);
                }
                if (!attendance.upsertMarks(*lessonId, marks)) {
                    return fail(QStringLiteral("Не удалось сохранить отметки"));
                }
            }
        }
    }

    if (!transaction.commit()) {
        return fail(QStringLiteral("Не удалось сохранить демонстрационные данные"));
    }
    return true;
}

} // namespace attendance
