#include "controllers/AuthController.h"

#include "core/SessionContext.h"
#include "services/AuthService.h"

namespace attendance {

AuthController::AuthController(AuthService &service, SessionContext &session, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_session(session)
{
}

bool AuthController::needsSetup() const
{
    return m_service.needsInitialSetup();
}

bool AuthController::loggedIn() const
{
    return m_session.isAuthenticated();
}

bool AuthController::isAdmin() const
{
    return m_session.hasRole(UserRole::Administrator);
}

QString AuthController::userFullName() const
{
    return m_session.fullName();
}

QString AuthController::userLogin() const
{
    return m_session.login();
}

QString AuthController::roleTitle() const
{
    const auto role = m_session.role();
    return role ? displayTitle(*role) : QString();
}

QVariantMap AuthController::setupAdministrator(const QString &login, const QString &fullName,
                                               const QString &password, const QString &confirmation)
{
    const OperationResult created = m_service.createInitialAdministrator(login, fullName, password, confirmation);
    if (!created.ok) {
        return created.toVariantMap();
    }
    const OperationResult signedIn = m_service.login(login, password);
    // Сначала загружаются данные, затем QML переключает экран.
    if (signedIn.ok) {
        emit sessionStarted();
    }
    emit stateChanged();
    return signedIn.toVariantMap();
}

QVariantMap AuthController::login(const QString &login, const QString &password)
{
    const OperationResult result = m_service.login(login, password);
    if (result.ok) {
        emit sessionStarted();
        emit stateChanged();
    }
    return result.toVariantMap();
}

void AuthController::logout()
{
    m_service.logout();
    emit stateChanged();
    emit sessionEnded();
}

QVariantMap AuthController::changePassword(const QString &currentPassword, const QString &newPassword,
                                           const QString &confirmation)
{
    return m_service.changePassword(currentPassword, newPassword, confirmation).toVariantMap();
}

} // namespace attendance
