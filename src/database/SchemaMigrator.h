#pragma once

#include <QSqlDatabase>
#include <QString>

namespace attendance {

// Создаёт и обновляет схему базы данных.
// Номер версии схемы хранится в PRAGMA user_version.
class SchemaMigrator
{
public:
    static constexpr int kCurrentVersion = 1;

    static bool migrate(QSqlDatabase &db, QString *error);
    static int currentVersion(QSqlDatabase &db);
};

} // namespace attendance
