#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QVariantMap>

namespace attendance {

class StudentService;
class VariantListModel;

class StudentController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *model READ model CONSTANT)
    Q_PROPERTY(qint64 groupFilter READ groupFilter WRITE setGroupFilter NOTIFY filterChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY filterChanged)

public:
    StudentController(StudentService &service, QObject *parent = nullptr);

    QAbstractItemModel *model() const;
    qint64 groupFilter() const;
    void setGroupFilter(qint64 groupId);
    QString searchText() const;
    void setSearchText(const QString &text);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantMap save(qint64 id, qint64 groupId, const QString &lastName, const QString &firstName,
                                 const QString &middleName, const QString &recordBook);
    Q_INVOKABLE QVariantMap remove(qint64 id);

signals:
    void filterChanged();
    void studentsChanged();

private:
    StudentService &m_service;
    VariantListModel *m_model;
    qint64 m_groupFilter = 0;
    QString m_searchText;
};

} // namespace attendance
