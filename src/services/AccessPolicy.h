#pragma once

#include "core/OperationResult.h"
#include "core/SessionContext.h"

namespace attendance {

enum class Permission {
    ViewCatalogs,     // просмотр групп, студентов, дисциплин
    ManageCatalogs,   // изменение групп, студентов, дисциплин
    MarkAttendance,   // ведение журнала посещаемости
    ViewStatistics,   // отчёты и выгрузка
    ManageUsers,      // учётные записи
    ViewAudit         // журнал действий
};

// Ролевая модель доступа. Проверка выполняется в каждом сервисе
// перед обращением к базе, независимо от того, что показывает интерфейс.
class AccessPolicy
{
public:
    static bool isAllowed(const SessionContext &session, Permission permission);
    static OperationResult check(const SessionContext &session, Permission permission);
};

} // namespace attendance
