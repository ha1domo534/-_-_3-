#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

namespace attendance {

class GroupService;
class VariantListModel;

class GroupController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *model READ model CONSTANT)
    Q_PROPERTY(QStringList faculties READ faculties CONSTANT)

public:
    GroupController(GroupService &service, QObject *parent = nullptr);

    QAbstractItemModel *model() const;
    QStringList faculties() const;

    Q_INVOKABLE void refresh();
    // id == 0 — новая группа.
    Q_INVOKABLE QVariantMap save(qint64 id, const QString &code, const QString &course, const QString &faculty);
    Q_INVOKABLE QVariantMap remove(qint64 id);

signals:
    void groupsChanged();

private:
    GroupService &m_service;
    VariantListModel *m_model;
};

} // namespace attendance
