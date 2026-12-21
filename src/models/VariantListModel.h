#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

namespace attendance {

// Универсальная модель списка для QML: каждая строка — словарь,
// ключи словаря становятся ролями модели.
class VariantListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit VariantListModel(QStringList roles, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    void setRows(QVector<QVariantMap> rows);
    const QVector<QVariantMap> &rows() const;

    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOfId(qint64 id) const;

signals:
    void countChanged();

private:
    QStringList m_roles;
    QVector<QVariantMap> m_rows;
};

} // namespace attendance
