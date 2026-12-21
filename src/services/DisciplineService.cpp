#include "services/DisciplineService.h"

#include "validation/InputValidator.h"

namespace attendance {

DisciplineService::DisciplineService(DisciplineRepository &disciplines, AuditRepository &audit,
                                     SessionContext &session)
    : ServiceBase(session, audit)
    , m_disciplines(disciplines)
{
}

QVector<Discipline> DisciplineService::list() const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::ViewCatalogs)) {
        return {};
    }
    return m_disciplines.findAll();
}

OperationResult DisciplineService::create(const QString &name, const QString &teacher,
                                          const QString &hoursText)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Discipline discipline;
    const OperationResult validation = validate(name, teacher, hoursText, &discipline);
    if (!validation.ok) {
        return validation;
    }
    const std::optional<qint64> id = m_disciplines.insert(discipline);
    if (!id) {
        return storageFailure(m_disciplines.lastErrorKind(),
                              QStringLiteral("Дисциплина с таким названием уже есть"), QStringLiteral("name"));
    }
    audit(QStringLiteral("Добавление дисциплины"), discipline.name);
    return OperationResult::success(QStringLiteral("Дисциплина добавлена"), *id);
}

OperationResult DisciplineService::update(qint64 id, const QString &name, const QString &teacher,
                                          const QString &hoursText)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Discipline discipline;
    const OperationResult validation = validate(name, teacher, hoursText, &discipline);
    if (!validation.ok) {
        return validation;
    }
    discipline.id = id;
    if (!m_disciplines.update(discipline)) {
        if (m_disciplines.lastErrorKind() == DbErrorKind::None) {
            return OperationResult::failure(QStringLiteral("Дисциплина не найдена"));
        }
        return storageFailure(m_disciplines.lastErrorKind(),
                              QStringLiteral("Дисциплина с таким названием уже есть"), QStringLiteral("name"));
    }
    audit(QStringLiteral("Изменение дисциплины"), discipline.name);
    return OperationResult::success(QStringLiteral("Изменения сохранены"), id);
}

OperationResult DisciplineService::remove(qint64 id)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Discipline> discipline = m_disciplines.findById(id);
    if (!discipline) {
        return OperationResult::failure(QStringLiteral("Дисциплина не найдена"));
    }
    if (!m_disciplines.remove(id)) {
        if (m_disciplines.lastErrorKind() == DbErrorKind::ForeignKeyViolation) {
            return OperationResult::failure(
                QStringLiteral("По дисциплине уже проводились занятия, удаление невозможно"));
        }
        return storageFailure(m_disciplines.lastErrorKind(), {});
    }
    audit(QStringLiteral("Удаление дисциплины"), discipline->name);
    return OperationResult::success(QStringLiteral("Дисциплина удалена"));
}

OperationResult DisciplineService::validate(const QString &name, const QString &teacher,
                                            const QString &hoursText, Discipline *out) const
{
    const QString normalizedName = InputValidator::normalize(name);
    const QString normalizedTeacher = InputValidator::normalize(teacher);

    ValidationResult check = InputValidator::validateDisciplineName(normalizedName);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("name"));
    }
    check = InputValidator::validateTeacherName(normalizedTeacher);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("teacher"));
    }
    int hours = 0;
    check = InputValidator::parseBoundedInt(hoursText, 1, InputValidator::kMaxPlannedHours,
                                            QStringLiteral("Часов по плану"), &hours);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("hours"));
    }
    out->name = normalizedName;
    out->teacherName = normalizedTeacher;
    out->plannedHours = hours;
    return OperationResult::success({});
}

} // namespace attendance
