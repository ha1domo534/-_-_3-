#include "controllers/GroupController.h"

#include "models/VariantListModel.h"
#include "services/GroupService.h"

namespace attendance {

GroupController::GroupController(GroupService &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_model(new VariantListModel({QStringLiteral("id"), QStringLiteral("code"), QStringLiteral("course"),
                                    QStringLiteral("faculty"), QStringLiteral("studentCount")},
                                   this))
{
}

QAbstractItemModel *GroupController::model() const
{
    return m_model;
}

QStringList GroupController::faculties() const
{
    return GroupService::faculties();
}

void GroupController::refresh()
{
    QVector<QVariantMap> rows;
    for (const Group &group : m_service.list()) {
        rows.push_back({
            {QStringLiteral("id"), group.id},
            {QStringLiteral("code"), group.code},
            {QStringLiteral("course"), group.course},
            {QStringLiteral("faculty"), group.faculty},
            {QStringLiteral("studentCount"), group.studentCount},
        });
    }
    m_model->setRows(std::move(rows));
}

QVariantMap GroupController::save(qint64 id, const QString &code, const QString &course, const QString &faculty)
{
    const OperationResult result = id > 0 ? m_service.update(id, code, course, faculty)
                                          : m_service.create(code, course, faculty);
    if (result.ok) {
        refresh();
        emit groupsChanged();
    }
    return result.toVariantMap();
}

QVariantMap GroupController::remove(qint64 id)
{
    const OperationResult result = m_service.remove(id);
    if (result.ok) {
        refresh();
        emit groupsChanged();
    }
    return result.toVariantMap();
}

} // namespace attendance
