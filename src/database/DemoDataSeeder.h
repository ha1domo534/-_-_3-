#pragma once

#include <QDate>
#include <QString>

namespace attendance {

class DatabaseManager;

// Заполняет пустую базу демонстрационными данными: группы 2 курса АВТФ,
// студенты, дисциплины осеннего семестра и отметки посещаемости.
// Включается переменной окружения ATTENDANCE_DEMO_DATA=1.
// Учётные записи не создаются: администратор задаётся при первом запуске.
class DemoDataSeeder
{
public:
    explicit DemoDataSeeder(DatabaseManager &database);

    static bool isRequested();

    // Ничего не делает, если в базе уже есть группы.
    bool seedIfEmpty(const QDate &semesterStart, const QDate &lastDay, QString *error);

private:
    DatabaseManager &m_database;
};

} // namespace attendance
