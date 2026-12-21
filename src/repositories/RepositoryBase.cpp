#include "repositories/RepositoryBase.h"

#include "database/DatabaseManager.h"

#include <QLoggingCategory>
#include <QSqlError>

Q_LOGGING_CATEGORY(lcRepository, "attendance.repository")

namespace attendance {

RepositoryBase::RepositoryBase(DatabaseManager &database)
    : m_database(database)
{
}

DbErrorKind RepositoryBase::lastErrorKind() const
{
    return m_lastErrorKind;
}

QSqlDatabase RepositoryBase::db() const
{
    return m_database.database();
}

bool RepositoryBase::prepare(QSqlQuery &query, const QString &sql) const
{
    m_lastErrorKind = DbErrorKind::None;
    if (!query.prepare(sql)) {
        registerError(query, "prepare");
        return false;
    }
    return true;
}

bool RepositoryBase::execute(QSqlQuery &query, const char *context) const
{
    if (!query.exec()) {
        registerError(query, context);
        return false;
    }
    m_lastErrorKind = DbErrorKind::None;
    return true;
}

void RepositoryBase::registerError(const QSqlQuery &query, const char *context) const
{
    const QString text = query.lastError().databaseText();
    if (text.contains(QLatin1String("UNIQUE constraint failed"))) {
        m_lastErrorKind = DbErrorKind::UniqueViolation;
    } else if (text.contains(QLatin1String("FOREIGN KEY constraint failed"))) {
        m_lastErrorKind = DbErrorKind::ForeignKeyViolation;
    } else if (text.contains(QLatin1String("constraint failed"))) {
        m_lastErrorKind = DbErrorKind::ConstraintViolation;
    } else {
        m_lastErrorKind = DbErrorKind::Other;
    }
    // В журнал пишется только текст ошибки СУБД, без значений параметров.
    qCWarning(lcRepository) << context << "failed:" << query.lastError().text();
}

} // namespace attendance
