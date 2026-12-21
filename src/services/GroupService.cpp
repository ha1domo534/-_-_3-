#include "services/GroupService.h"

#include "validation/InputValidator.h"

namespace attendance {

GroupService::GroupService(GroupRepository &groups, AuditRepository &audit, SessionContext &session)
    : ServiceBase(session, audit)
    , m_groups(groups)
{
}

const QStringList &GroupService::faculties()
{
    static const QStringList kFaculties = {
        QStringLiteral("АВТФ"), QStringLiteral("ФЛА"), QStringLiteral("МТФ"),
        QStringLiteral("ФМА"),  QStringLiteral("ФПМИ"), QStringLiteral("РЭФ"),
        QStringLiteral("ФТФ"),  QStringLiteral("ФЭН"), QStringLiteral("ФБ"),
        QStringLiteral("ФГО"),  QStringLiteral("ИСТР"),
    };
    return kFaculties;
}

QVector<Group> GroupService::list() const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::ViewCatalogs)) {
        return {};
    }
    return m_groups.findAll();
}

OperationResult GroupService::create(const QString &code, const QString &courseText,
                                     const QString &faculty)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Group group;
    const OperationResult validation = validate(code, courseText, faculty, &group);
    if (!validation.ok) {
        return validation;
    }
    const std::optional<qint64> id = m_groups.insert(group);
    if (!id) {
        return storageFailure(m_groups.lastErrorKind(), QStringLiteral("Группа с таким шифром уже есть"),
                              QStringLiteral("code"));
    }
    audit(QStringLiteral("Добавление группы"), group.code);
    return OperationResult::success(QStringLiteral("Группа %1 добавлена").arg(group.code), *id);
}

OperationResult GroupService::update(qint64 id, const QString &code, const QString &courseText,
                                     const QString &faculty)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Group group;
    const OperationResult validation = validate(code, courseText, faculty, &group);
    if (!validation.ok) {
        return validation;
    }
    group.id = id;
    if (!m_groups.update(group)) {
        if (m_groups.lastErrorKind() == DbErrorKind::None) {
            return OperationResult::failure(QStringLiteral("Группа не найдена"));
        }
        return storageFailure(m_groups.lastErrorKind(), QStringLiteral("Группа с таким шифром уже есть"),
                              QStringLiteral("code"));
    }
    audit(QStringLiteral("Изменение группы"), group.code);
    return OperationResult::success(QStringLiteral("Изменения сохранены"), id);
}

OperationResult GroupService::remove(qint64 id)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Group> group = m_groups.findById(id);
    if (!group) {
        return OperationResult::failure(QStringLiteral("Группа не найдена"));
    }
    if (group->studentCount > 0) {
        return OperationResult::failure(
            QStringLiteral("В группе есть студенты. Сначала переведите или удалите их"));
    }
    if (!m_groups.remove(id)) {
        return storageFailure(m_groups.lastErrorKind(), {});
    }
    audit(QStringLiteral("Удаление группы"), group->code);
    return OperationResult::success(QStringLiteral("Группа удалена"));
}

OperationResult GroupService::validate(const QString &code, const QString &courseText,
                                       const QString &faculty, Group *out) const
{
    const QString normalizedCode = InputValidator::normalize(code);
    const ValidationResult codeCheck = InputValidator::validateGroupCode(normalizedCode);
    if (!codeCheck.ok) {
        return OperationResult::failure(codeCheck.message, QStringLiteral("code"));
    }
    int course = 0;
    const ValidationResult courseCheck = InputValidator::parseBoundedInt(
        courseText, InputValidator::kMinCourse, InputValidator::kMaxCourse, QStringLiteral("Курс"), &course);
    if (!courseCheck.ok) {
        return OperationResult::failure(courseCheck.message, QStringLiteral("course"));
    }
    if (!faculties().contains(faculty)) {
        return OperationResult::failure(QStringLiteral("Выберите факультет из списка"), QStringLiteral("faculty"));
    }
    out->code = normalizedCode;
    out->course = course;
    out->faculty = faculty;
    return OperationResult::success({});
}

} // namespace attendance
