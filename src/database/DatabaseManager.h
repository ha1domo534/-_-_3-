#pragma once

#include <QSqlDatabase>
#include <QString>

namespace attendance {

// Владеет подключением к SQLite: открывает файл, настраивает PRAGMA,
// применяет миграции схемы и ограничивает права доступа к файлу.
class DatabaseManager
{
public:
    explicit DatabaseManager(QString connectionName = QStringLiteral("attendance"));
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    // Путь ":memory:" открывает базу в оперативной памяти (используется в тестах).
    bool open(const QString &path);
    void close();
    bool isOpen() const;

    QSqlDatabase database() const;
    QString lastError() const;

    // ATTENDANCE_DB_PATH или каталог данных приложения.
    static QString defaultDatabasePath();

private:
    bool configureConnection();
    static void restrictFilePermissions(const QString &path);

    QString m_connectionName;
    QString m_lastError;
};

} // namespace attendance
