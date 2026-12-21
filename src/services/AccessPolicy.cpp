#include "services/AccessPolicy.h"

namespace attendance {

bool AccessPolicy::isAllowed(const SessionContext &session, Permission permission)
{
    if (!session.isAuthenticated()) {
        return false;
    }
    if (session.hasRole(UserRole::Administrator)) {
        return true;
    }
    switch (permission) {
    case Permission::ViewCatalogs:
    case Permission::MarkAttendance:
    case Permission::ViewStatistics:
        return true;
    case Permission::ManageCatalogs:
    case Permission::ManageUsers:
    case Permission::ViewAudit:
        return false;
    }
    return false;
}

OperationResult AccessPolicy::check(const SessionContext &session, Permission permission)
{
    if (!session.isAuthenticated()) {
        return OperationResult::failure(QStringLiteral("Необходимо войти в систему"));
    }
    if (!isAllowed(session, permission)) {
        return OperationResult::failure(QStringLiteral("Недостаточно прав для выполнения операции"));
    }
    return OperationResult::success({});
}

} // namespace attendance
