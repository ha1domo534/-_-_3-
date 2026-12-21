#include "controllers/UserController.h"

#include "models/VariantListModel.h"
#include "repositories/AuditRepository.h"
#include "services/AccessPolicy.h"
#include "services/AuthService.h"

namespace attendance {

namespace {
constexpr int kAuditRowsShown = 300;
}

UserController::UserController(AuthService &auth, AuditRepository &audit, SessionContext &session,
                               QObject *parent)
    : QObject(parent)
    , m_auth(auth)
    , m_audit(audit)
    , m_session(session)
    , m_model(new VariantListModel({QStringLiteral("id"), QStringLiteral("login"), QStringLiteral("fullName"),
                                    QStringLiteral("roleTitle"), QStringLiteral("stateText"),
                                    QStringLiteral("isCurrent")},
                                   this))
    , m_auditModel(new VariantListModel({QStringLiteral("createdAt"), QStringLiteral("login"),
                                         QStringLiteral("action"), QStringLiteral("details")},
                                        this))
{
}

QAbstractItemModel *UserController::model() const
{
    return m_model;
}

QAbstractItemModel *UserController::auditModel() const
{
    return m_auditModel;
}

QVariantList UserController::roles() const
{
    QVariantList result;
    for (auto role : {UserRole::Teacher, UserRole::Administrator}) {
        result.push_back(QVariantMap{{QStringLiteral("value"), toDbValue(role)},
                                     {QStringLiteral("title"), displayTitle(role)}});
    }
    return result;
}

void UserController::refresh()
{
    const QDateTime now = QDateTime::currentDateTime();
    QVector<QVariantMap> rows;
    for (const User &user : m_auth.listUsers()) {
        const bool locked = user.lockedUntil.isValid() && user.lockedUntil > now;
        rows.push_back({
            {QStringLiteral("id"), user.id},
            {QStringLiteral("login"), user.login},
            {QStringLiteral("fullName"), user.fullName},
            {QStringLiteral("roleTitle"), displayTitle(user.role)},
            {QStringLiteral("stateText"),
             locked ? QStringLiteral("Заблокирован до %1").arg(user.lockedUntil.toString(QStringLiteral("HH:mm")))
                    : QStringLiteral("Активен")},
            {QStringLiteral("isCurrent"), user.id == m_session.userId()},
        });
    }
    m_model->setRows(std::move(rows));
}

void UserController::refreshAudit()
{
    QVector<QVariantMap> rows;
    if (AccessPolicy::isAllowed(m_session, Permission::ViewAudit)) {
        for (const AuditEntry &entry : m_audit.findRecent(kAuditRowsShown)) {
            rows.push_back({
                {QStringLiteral("createdAt"), entry.createdAt.toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))},
                {QStringLiteral("login"), entry.userLogin},
                {QStringLiteral("action"), entry.action},
                {QStringLiteral("details"), entry.details},
            });
        }
    }
    m_auditModel->setRows(std::move(rows));
}

QVariantMap UserController::createUser(const QString &login, const QString &fullName, const QString &password,
                                       const QString &confirmation, const QString &role)
{
    const OperationResult result = m_auth.createUser(login, fullName, password, confirmation, role);
    if (result.ok) {
        refresh();
    }
    return result.toVariantMap();
}

QVariantMap UserController::removeUser(qint64 id)
{
    const OperationResult result = m_auth.removeUser(id);
    if (result.ok) {
        refresh();
    }
    return result.toVariantMap();
}

} // namespace attendance
