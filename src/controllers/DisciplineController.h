#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QVariantMap>

namespace attendance {

class DisciplineService;
class VariantListModel;

class DisciplineController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *model READ model CONSTANT)

public:
    DisciplineController(DisciplineService &service, QObject *parent = nullptr);

    QAbstractItemModel *model() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantMap save(qint64 id, const QString &name, const QString &teacher, const QString &hours);
    Q_INVOKABLE QVariantMap remove(qint64 id);

signals:
    void disciplinesChanged();

private:
    DisciplineService &m_service;
    VariantListModel *m_model;
};

} // namespace attendance
