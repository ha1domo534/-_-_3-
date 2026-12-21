#include "models/VariantListModel.h"

namespace attendance {

VariantListModel::VariantListModel(QStringList roles, QObject *parent)
    : QAbstractListModel(parent)
    , m_roles(std::move(roles))
{
}

int VariantListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant VariantListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }
    const int roleIndex = role - Qt::UserRole - 1;
    if (roleIndex < 0 || roleIndex >= m_roles.size()) {
        return {};
    }
    return m_rows.at(index.row()).value(m_roles.at(roleIndex));
}

QHash<int, QByteArray> VariantListModel::roleNames() const
{
    QHash<int, QByteArray> names;
    for (int i = 0; i < m_roles.size(); ++i) {
        names.insert(Qt::UserRole + 1 + i, m_roles.at(i).toUtf8());
    }
    return names;
}

int VariantListModel::count() const
{
    return static_cast<int>(m_rows.size());
}

void VariantListModel::setRows(QVector<QVariantMap> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
    emit countChanged();
}

const QVector<QVariantMap> &VariantListModel::rows() const
{
    return m_rows;
}

QVariantMap VariantListModel::get(int row) const
{
    if (row < 0 || row >= m_rows.size()) {
        return {};
    }
    return m_rows.at(row);
}

int VariantListModel::indexOfId(qint64 id) const
{
    for (int i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).value(QStringLiteral("id")).toLongLong() == id) {
            return i;
        }
    }
    return -1;
}

} // namespace attendance
