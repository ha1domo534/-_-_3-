#include "controllers/DisciplineController.h"

#include "models/VariantListModel.h"
#include "services/DisciplineService.h"

namespace attendance {

DisciplineController::DisciplineController(DisciplineService &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_model(new VariantListModel({QStringLiteral("id"), QStringLiteral("name"),
                                    QStringLiteral("teacherName"), QStringLiteral("plannedHours")},
                                   this))
{
}

QAbstractItemModel *DisciplineController::model() const
{
    return m_model;
}

void DisciplineController::refresh()
{
    QVector<QVariantMap> rows;
    for (const Discipline &discipline : m_service.list()) {
        rows.push_back({
            {QStringLiteral("id"), discipline.id},
            {QStringLiteral("name"), discipline.name},
            {QStringLiteral("teacherName"), discipline.teacherName},
            {QStringLiteral("plannedHours"), discipline.plannedHours},
        });
    }
    m_model->setRows(std::move(rows));
}

QVariantMap DisciplineController::save(qint64 id, const QString &name, const QString &teacher,
                                       const QString &hours)
{
    const OperationResult result = id > 0 ? m_service.update(id, name, teacher, hours)
                                          : m_service.create(name, teacher, hours);
    if (result.ok) {
        refresh();
        emit disciplinesChanged();
    }
    return result.toVariantMap();
}

QVariantMap DisciplineController::remove(qint64 id)
{
    const OperationResult result = m_service.remove(id);
    if (result.ok) {
        refresh();
        emit disciplinesChanged();
    }
    return result.toVariantMap();
}

} // namespace attendance
