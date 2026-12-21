#include "core/OperationResult.h"

namespace attendance {

OperationResult OperationResult::success(const QString &message, qint64 id)
{
    OperationResult result;
    result.ok = true;
    result.message = message;
    result.id = id;
    return result;
}

OperationResult OperationResult::failure(const QString &message, const QString &field)
{
    OperationResult result;
    result.ok = false;
    result.message = message;
    result.field = field;
    return result;
}

QVariantMap OperationResult::toVariantMap() const
{
    return {
        {QStringLiteral("ok"), ok},
        {QStringLiteral("message"), message},
        {QStringLiteral("field"), field},
        {QStringLiteral("id"), id},
    };
}

} // namespace attendance
