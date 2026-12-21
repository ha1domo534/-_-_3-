#include "controllers/StudentController.h"

#include "models/VariantListModel.h"
#include "services/StudentService.h"

namespace attendance {

StudentController::StudentController(StudentService &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_model(new VariantListModel({QStringLiteral("id"), QStringLiteral("number"), QStringLiteral("groupId"),
                                    QStringLiteral("groupCode"), QStringLiteral("lastName"),
                                    QStringLiteral("firstName"), QStringLiteral("middleName"),
                                    QStringLiteral("fullName"), QStringLiteral("recordBook")},
                                   this))
{
}

QAbstractItemModel *StudentController::model() const
{
    return m_model;
}

qint64 StudentController::groupFilter() const
{
    return m_groupFilter;
}

void StudentController::setGroupFilter(qint64 groupId)
{
    if (m_groupFilter == groupId) {
        return;
    }
    m_groupFilter = groupId;
    emit filterChanged();
    refresh();
}

QString StudentController::searchText() const
{
    return m_searchText;
}

void StudentController::setSearchText(const QString &text)
{
    const QString limited = text.left(StudentService::kMaxSearchLength);
    if (m_searchText == limited) {
        return;
    }
    m_searchText = limited;
    emit filterChanged();
    refresh();
}

void StudentController::refresh()
{
    QVector<QVariantMap> rows;
    int number = 1;
    for (const Student &student : m_service.list(m_groupFilter, m_searchText)) {
        rows.push_back({
            {QStringLiteral("id"), student.id},
            {QStringLiteral("number"), number++},
            {QStringLiteral("groupId"), student.groupId},
            {QStringLiteral("groupCode"), student.groupCode},
            {QStringLiteral("lastName"), student.lastName},
            {QStringLiteral("firstName"), student.firstName},
            {QStringLiteral("middleName"), student.middleName},
            {QStringLiteral("fullName"), student.fullName()},
            {QStringLiteral("recordBook"), student.recordBook},
        });
    }
    m_model->setRows(std::move(rows));
}

QVariantMap StudentController::save(qint64 id, qint64 groupId, const QString &lastName,
                                    const QString &firstName, const QString &middleName,
                                    const QString &recordBook)
{
    const StudentInput input{lastName, firstName, middleName, recordBook};
    const OperationResult result = id > 0 ? m_service.update(id, groupId, input)
                                          : m_service.create(groupId, input);
    if (result.ok) {
        refresh();
        emit studentsChanged();
    }
    return result.toVariantMap();
}

QVariantMap StudentController::remove(qint64 id)
{
    const OperationResult result = m_service.remove(id);
    if (result.ok) {
        refresh();
        emit studentsChanged();
    }
    return result.toVariantMap();
}

} // namespace attendance
