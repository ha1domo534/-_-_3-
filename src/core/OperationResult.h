#pragma once

#include <QString>
#include <QVariantMap>

namespace attendance {

// Результат операции, который сервисы возвращают контроллерам,
// а контроллеры передают в QML в виде словаря.
struct OperationResult {
    bool ok = false;
    QString message;
    QString field;    // имя поля формы, к которому относится ошибка
    qint64 id = 0;    // идентификатор созданной записи

    static OperationResult success(const QString &message, qint64 id = 0);
    static OperationResult failure(const QString &message, const QString &field = {});

    QVariantMap toVariantMap() const;
};

} // namespace attendance
