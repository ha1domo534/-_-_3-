#pragma once

#include <QObject>
#include <QVariantMap>

namespace attendance {

class AuthService;
class SessionContext;

// Вход, выход, первичная настройка и смена пароля.
class AuthController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool needsSetup READ needsSetup NOTIFY stateChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY stateChanged)
    Q_PROPERTY(bool isAdmin READ isAdmin NOTIFY stateChanged)
    Q_PROPERTY(QString userFullName READ userFullName NOTIFY stateChanged)
    Q_PROPERTY(QString userLogin READ userLogin NOTIFY stateChanged)
    Q_PROPERTY(QString roleTitle READ roleTitle NOTIFY stateChanged)

public:
    AuthController(AuthService &service, SessionContext &session, QObject *parent = nullptr);

    bool needsSetup() const;
    bool loggedIn() const;
    bool isAdmin() const;
    QString userFullName() const;
    QString userLogin() const;
    QString roleTitle() const;

    Q_INVOKABLE QVariantMap setupAdministrator(const QString &login, const QString &fullName,
                                               const QString &password, const QString &confirmation);
    Q_INVOKABLE QVariantMap login(const QString &login, const QString &password);
    Q_INVOKABLE void logout();
    Q_INVOKABLE QVariantMap changePassword(const QString &currentPassword, const QString &newPassword,
                                           const QString &confirmation);

signals:
    void stateChanged();
    void sessionStarted();
    void sessionEnded();

private:
    AuthService &m_service;
    SessionContext &m_session;
};

} // namespace attendance
