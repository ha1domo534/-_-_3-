#include "services/StudentService.h"

#include "validation/InputValidator.h"

namespace attendance {

StudentService::StudentService(StudentRepository &students, GroupRepository &groups,
                               AuditRepository &audit, SessionContext &session)
    : ServiceBase(session, audit)
    , m_students(students)
    , m_groups(groups)
{
}

QVector<Student> StudentService::list(qint64 groupId, const QString &search) const
{
    if (!AccessPolicy::isAllowed(m_session, Permission::ViewCatalogs)) {
        return {};
    }
    const QVector<Student> all = m_students.findByGroup(groupId);
    const QString needle = InputValidator::normalize(search).left(kMaxSearchLength);
    if (needle.isEmpty()) {
        return all;
    }
    QVector<Student> filtered;
    for (const Student &student : all) {
        if (student.fullName().contains(needle, Qt::CaseInsensitive)
            || student.recordBook.contains(needle)) {
            filtered.push_back(student);
        }
    }
    return filtered;
}

OperationResult StudentService::create(qint64 groupId, const StudentInput &input)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Student student;
    const OperationResult validation = validate(groupId, input, &student);
    if (!validation.ok) {
        return validation;
    }
    const std::optional<qint64> id = m_students.insert(student);
    if (!id) {
        return storageFailure(m_students.lastErrorKind(),
                              QStringLiteral("Студент с таким номером зачётной книжки уже есть"),
                              QStringLiteral("recordBook"));
    }
    audit(QStringLiteral("Добавление студента"),
          QStringLiteral("%1, зач. кн. %2").arg(student.shortName(), student.recordBook));
    return OperationResult::success(QStringLiteral("Студент %1 добавлен").arg(student.shortName()), *id);
}

OperationResult StudentService::update(qint64 id, qint64 groupId, const StudentInput &input)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    Student student;
    const OperationResult validation = validate(groupId, input, &student);
    if (!validation.ok) {
        return validation;
    }
    student.id = id;
    if (!m_students.update(student)) {
        if (m_students.lastErrorKind() == DbErrorKind::None) {
            return OperationResult::failure(QStringLiteral("Студент не найден"));
        }
        return storageFailure(m_students.lastErrorKind(),
                              QStringLiteral("Студент с таким номером зачётной книжки уже есть"),
                              QStringLiteral("recordBook"));
    }
    audit(QStringLiteral("Изменение студента"), student.shortName());
    return OperationResult::success(QStringLiteral("Изменения сохранены"), id);
}

OperationResult StudentService::remove(qint64 id)
{
    const OperationResult permission = checkPermission(Permission::ManageCatalogs);
    if (!permission.ok) {
        return permission;
    }
    const std::optional<Student> student = m_students.findById(id);
    if (!student) {
        return OperationResult::failure(QStringLiteral("Студент не найден"));
    }
    if (!m_students.remove(id)) {
        return storageFailure(m_students.lastErrorKind(), {});
    }
    audit(QStringLiteral("Удаление студента"),
          QStringLiteral("%1, зач. кн. %2").arg(student->shortName(), student->recordBook));
    return OperationResult::success(QStringLiteral("Студент удалён"));
}

OperationResult StudentService::validate(qint64 groupId, const StudentInput &input, Student *out) const
{
    if (groupId <= 0 || !m_groups.findById(groupId)) {
        return OperationResult::failure(QStringLiteral("Выберите группу"), QStringLiteral("group"));
    }

    const QString lastName = InputValidator::normalize(input.lastName);
    const QString firstName = InputValidator::normalize(input.firstName);
    const QString middleName = InputValidator::normalize(input.middleName);
    const QString recordBook = InputValidator::normalize(input.recordBook);

    ValidationResult check = InputValidator::validatePersonName(lastName, QStringLiteral("Фамилия"));
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("lastName"));
    }
    check = InputValidator::validatePersonName(firstName, QStringLiteral("Имя"));
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("firstName"));
    }
    check = InputValidator::validatePersonName(middleName, QStringLiteral("Отчество"), false);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("middleName"));
    }
    check = InputValidator::validateRecordBook(recordBook);
    if (!check.ok) {
        return OperationResult::failure(check.message, QStringLiteral("recordBook"));
    }

    out->groupId = groupId;
    out->lastName = lastName;
    out->firstName = firstName;
    out->middleName = middleName;
    out->recordBook = recordBook;
    return OperationResult::success({});
}

} // namespace attendance
