#pragma once

#include "core/OperationResult.h"
#include "core/SessionContext.h"
#include "repositories/AuditRepository.h"
#include "repositories/RepositoryBase.h"
#include "services/AccessPolicy.h"

namespace attendance {

// Общие зависимости прикладных сервисов: текущая сессия и журнал действий.
class ServiceBase
{
protected:
    ServiceBase(SessionContext &session, AuditRepository &audit)
        : m_session(session)
        , m_audit(audit)
    {
    }

    OperationResult checkPermission(Permission permission) const
    {
        return AccessPolicy::check(m_session, permission);
    }

    void audit(const QString &action, const QString &details = {}) const
    {
        m_audit.append(m_session.userId(), m_session.login(), action, details);
    }

    // Перевод ошибки СУБД в сообщение для пользователя.
    // Технические подробности остаются в журнале приложения.
    static OperationResult storageFailure(DbErrorKind kind, const QString &uniqueMessage,
                                          const QString &uniqueField = {})
    {
        switch (kind) {
        case DbErrorKind::UniqueViolation:
            return OperationResult::failure(uniqueMessage, uniqueField);
        case DbErrorKind::ForeignKeyViolation:
            return OperationResult::failure(
                QStringLiteral("Операция невозможна: запись связана с другими данными"));
        case DbErrorKind::ConstraintViolation:
            return OperationResult::failure(QStringLiteral("Данные не прошли проверку ограничений базы"));
        case DbErrorKind::None:
        case DbErrorKind::Other:
            break;
        }
        return OperationResult::failure(QStringLiteral("Ошибка при обращении к базе данных"));
    }

    SessionContext &m_session;
    AuditRepository &m_audit;
};

} // namespace attendance
