#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace attendance {

class AuthService;
class AuditRepository;
class SessionContext;
class VariantListModel;

// Учётные записи и журнал действий (доступно администратору).
class UserController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *model READ model CONSTANT)
    Q_PROPERTY(QAbstractItemModel *auditModel READ auditModel CONSTANT)
    Q_PROPERTY(QVariantList roles READ roles CONSTANT)

public:
    UserController(AuthService &auth, AuditRepository &audit, SessionContext &session, QObject *parent = nullptr);

    QAbstractItemModel *model() const;
    QAbstractItemModel *auditModel() const;
    QVariantList roles() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void refreshAudit();
    Q_INVOKABLE QVariantMap createUser(const QString &login, const QString &fullName, const QString &password,
                                       const QString &confirmation, const QString &role);
    Q_INVOKABLE QVariantMap removeUser(qint64 id);

private:
    AuthService &m_auth;
    AuditRepository &m_audit;
    SessionContext &m_session;
    VariantListModel *m_model;
    VariantListModel *m_auditModel;
};

} // namespace attendance
