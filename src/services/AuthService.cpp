#include "services/AuthService.h"

#include "validation/InputValidator.h"

#include <cmath>

namespace attendance {

namespace {

const QString kInvalidCredentials = QStringLiteral("Неверный логин или пароль");

// Соль для холостого вычисления хэша при неизвестном логине:
// время ответа не выдаёт, существует ли учётная запись.
const QByteArray &dummySalt()
{
    static const QByteArray salt(PasswordHasher::kSaltLength, '\x5a');
    return salt;
}

} // namespace

AuthService::AuthService(UserRepository &users, AuditRepository &audit, SessionContext &session,
                         PasswordHasher hasher, Clock clock)
    : ServiceBase(session, audit)
    , m_users(users)
    , m_hasher(hasher)
    , m_clock(std::move(clock))
{
}

bool AuthService::needsInitialSetup() const
{
    return m_users.count() == 0;
}

OperationResult AuthService::createInitialAdministrator(const QString &login, const QString &fullName,
                                                        const QString &password,
                                                        const QString &confirmation)
{
    if (!needsInitialSetup()) {
        return OperationResult::failure(QStringLiteral("Первичная настройка уже выполнена"));
    }
    const OperationResult validation = validateNewAccount(login, fullName, password, confirmation);
    if (!validation.ok) {
        return validation;
    }
    const OperationResult stored = storeUser(login.trimmed(), InputValidator::normalize(fullName),
                                             password, UserRole::Administrator);
    if (stored.ok) {
        auditFor(stored.id, login.trimmed(), QStringLiteral("Первичная настройка"),
                 QStringLiteral("Создан администратор"));
    }
    return stored;
}

OperationResult AuthService::login(const QString &loginText, const QString &password)
{
    const QString login = loginText.trimmed();
    if (login.isEmpty() || password.isEmpty()) {
        return OperationResult::failure(QStringLiteral("Введите логин и пароль"));
    }
    if (!InputValidator::validateLogin(login).ok || password.size() > InputValidator::kMaxPasswordLength) {
        m_hasher.hash(password.left(InputValidator::kMaxPasswordLength), dummySalt());
        return OperationResult::failure(kInvalidCredentials);
    }

    const std::optional<User> user = m_users.findByLogin(login);
    if (!user) {
        m_hasher.hash(password, dummySalt());
        auditFor(0, login, QStringLiteral("Неудачный вход"), QStringLiteral("Неизвестный логин"));
        return OperationResult::failure(kInvalidCredentials);
    }

    const QDateTime now = m_clock();
    if (user->lockedUntil.isValid() && user->lockedUntil > now) {
        const qint64 secondsLeft = now.secsTo(user->lockedUntil);
        const qint64 minutesLeft = std::max<qint64>(1, (secondsLeft + 59) / 60);
        return OperationResult::failure(
            QStringLiteral("Вход временно заблокирован. Повторите через %1 мин.").arg(minutesLeft));
    }

    if (!m_hasher.verify(password, user->passwordSalt, user->passwordHash)) {
        int attempts = user->failedAttempts + 1;
        QDateTime lockedUntil;
        if (attempts >= kMaxFailedAttempts) {
            lockedUntil = now.addSecs(kLockSeconds);
            attempts = 0;
        }
        m_users.updateLoginState(user->id, attempts, lockedUntil);
        if (lockedUntil.isValid()) {
            auditFor(user->id, user->login, QStringLiteral("Блокировка входа"),
                     QStringLiteral("Превышено число попыток"));
            return OperationResult::failure(
                QStringLiteral("Превышено число попыток. Вход заблокирован на %1 мин.").arg(kLockSeconds / 60));
        }
        auditFor(user->id, user->login, QStringLiteral("Неудачный вход"), QStringLiteral("Неверный пароль"));
        return OperationResult::failure(kInvalidCredentials);
    }

    m_users.updateLoginState(user->id, 0, QDateTime());
    m_session.signIn(*user);
    audit(QStringLiteral("Вход в систему"));
    return OperationResult::success(QStringLiteral("Вход выполнен"), user->id);
}

void AuthService::logout()
{
    if (m_session.isAuthenticated()) {
        audit(QStringLiteral("Выход из системы"));
    }
    m_session.signOut();
}

OperationResult AuthService::changePassword(const QString &currentPassword, const QString &newPassword,
                                            const QString &confirmation)
{
    if (!m_session.isAuthenticated()) {
        return OperationResult::failure(QStringLiteral("Необходимо войти в систему"));
    }
    const std::optional<User> user = m_users.findById(m_session.userId());
    if (!user) {
        return OperationResult::failure(QStringLiteral("Учётная запись не найдена"));
    }
    if (currentPassword.size() > InputValidator::kMaxPasswordLength
        || !m_hasher.verify(currentPassword, user->passwordSalt, user->passwordHash)) {
        return OperationResult::failure(QStringLiteral("Текущий пароль указан неверно"),
                                        QStringLiteral("currentPassword"));
    }
    const ValidationResult passwordCheck = InputValidator::validatePassword(newPassword);
    if (!passwordCheck.ok) {
        return OperationResult::failure(passwordCheck.message, QStringLiteral("newPassword"));
    }
    if (newPassword != confirmation) {
        return OperationResult::failure(QStringLiteral("Пароли не совпадают"), QStringLiteral("confirmation"));
    }
    if (newPassword == currentPassword) {
        return OperationResult::failure(QStringLiteral("Новый пароль совпадает с текущим"),
                                        QStringLiteral("newPassword"));
    }
    const QByteArray salt = m_hasher.generateSalt();
    if (!m_users.updatePassword(user->id, m_hasher.hash(newPassword, salt), salt)) {
        return OperationResult::failure(QStringLiteral("Не удалось сохранить пароль"));
    }
    audit(QStringLiteral("Смена пароля"));
    return OperationResult::success(QStringLiteral("Пароль изменён"));
}

QVector<User> AuthService::listUsers() const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::ManageUsers)) {
        return {};
    }
    return m_users.findAll();
}

OperationResult AuthService::createUser(const QString &login, const QString &fullName,
                                        const QString &password, const QString &confirmation,
                                        const QString &roleValue)
{
    const OperationResult permission = checkPermission(Permission::ManageUsers);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<UserRole> role = userRoleFromDb(roleValue);
    if (!role) {
        return OperationResult::failure(QStringLiteral("Выберите роль"), QStringLiteral("role"));
    }
    const OperationResult validation = validateNewAccount(login, fullName, password, confirmation);
    if (!validation.ok) {
        return validation;
    }
    const OperationResult stored = storeUser(login.trimmed(), InputValidator::normalize(fullName),
                                             password, *role);
    if (stored.ok) {
        audit(QStringLiteral("Создание пользователя"),
              QStringLiteral("%1 (%2)").arg(login.trimmed(), displayTitle(*role)));
    }
    return stored;
}

OperationResult AuthService::removeUser(qint64 userId)
{
    const OperationResult permission = checkPermission(Permission::ManageUsers);
    if (!permission.ok) {
        return permission;
    }
    if (userId == m_session.userId()) {
        return OperationResult::failure(QStringLiteral("Нельзя удалить собственную учётную запись"));
    }
    const std::optional<User> user = m_users.findById(userId);
    if (!user) {
        return OperationResult::failure(QStringLiteral("Пользователь не найден"));
    }
    if (user->role == UserRole::Administrator && m_users.countByRole(UserRole::Administrator) <= 1) {
        return OperationResult::failure(QStringLiteral("Нельзя удалить последнего администратора"));
    }
    if (!m_users.remove(userId)) {
        return storageFailure(m_users.lastErrorKind(), {});
    }
    audit(QStringLiteral("Удаление пользователя"), user->login);
    return OperationResult::success(QStringLiteral("Пользователь удалён"));
}

OperationResult AuthService::validateNewAccount(const QString &login, const QString &fullName,
                                                const QString &password,
                                                const QString &confirmation) const
{
    const ValidationResult loginCheck = InputValidator::validateLogin(login.trimmed());
    if (!loginCheck.ok) {
        return OperationResult::failure(loginCheck.message, QStringLiteral("login"));
    }
    const ValidationResult nameCheck = InputValidator::validateFullName(InputValidator::normalize(fullName));
    if (!nameCheck.ok) {
        return OperationResult::failure(nameCheck.message, QStringLiteral("fullName"));
    }
    const ValidationResult passwordCheck = InputValidator::validatePassword(password);
    if (!passwordCheck.ok) {
        return OperationResult::failure(passwordCheck.message, QStringLiteral("password"));
    }
    if (password != confirmation) {
        return OperationResult::failure(QStringLiteral("Пароли не совпадают"), QStringLiteral("confirmation"));
    }
    if (password.contains(login.trimmed(), Qt::CaseInsensitive)) {
        return OperationResult::failure(QStringLiteral("Пароль не должен содержать логин"),
                                        QStringLiteral("password"));
    }
    return OperationResult::success({});
}

OperationResult AuthService::storeUser(const QString &login, const QString &fullName,
                                       const QString &password, UserRole role)
{
    User user;
    user.login = login;
    user.fullName = fullName;
    user.role = role;
    user.passwordSalt = m_hasher.generateSalt();
    user.passwordHash = m_hasher.hash(password, user.passwordSalt);

    const std::optional<qint64> id = m_users.insert(user);
    if (!id) {
        return storageFailure(m_users.lastErrorKind(), QStringLiteral("Логин уже занят"),
                              QStringLiteral("login"));
    }
    return OperationResult::success(QStringLiteral("Учётная запись создана"), *id);
}

void AuthService::auditFor(qint64 userId, const QString &login, const QString &action,
                           const QString &details)
{
    m_audit.append(userId, login, action, details);
}

} // namespace attendance
