#pragma once

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>

namespace attendance {

class DatabaseManager;

// Пустая QString по умолчанию является null и записывалась бы как NULL.
// Для текстовых столбцов NOT NULL передаётся пустая строка.
inline QString notNull(const QString &value)
{
    return value.isNull() ? QStringLiteral("") : value;
}

enum class DbErrorKind {
    None,
    UniqueViolation,
    ForeignKeyViolation,
    ConstraintViolation,
    Other
};

// Общая часть репозиториев: создание запросов и разбор ошибок СУБД.
// Все запросы выполняются только через prepare() + bindValue():
// пользовательские данные никогда не попадают в текст SQL.
class RepositoryBase
{
public:
    DbErrorKind lastErrorKind() const;

protected:
    explicit RepositoryBase(DatabaseManager &database);
    ~RepositoryBase() = default;

    QSqlDatabase db() const;
    bool prepare(QSqlQuery &query, const QString &sql) const;
    bool execute(QSqlQuery &query, const char *context) const;

private:
    void registerError(const QSqlQuery &query, const char *context) const;

    DatabaseManager &m_database;
    mutable DbErrorKind m_lastErrorKind = DbErrorKind::None;
};

} // namespace attendance
