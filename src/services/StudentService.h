#pragma once

#include "core/Entities.h"
#include "repositories/GroupRepository.h"
#include "repositories/StudentRepository.h"
#include "services/ServiceBase.h"

#include <QVector>

namespace attendance {

struct StudentInput {
    QString lastName;
    QString firstName;
    QString middleName;
    QString recordBook;
};

class StudentService : public ServiceBase
{
public:
    static constexpr int kMaxSearchLength = 50;

    StudentService(StudentRepository &students, GroupRepository &groups, AuditRepository &audit,
                   SessionContext &session);

    // Поиск по ФИО и номеру зачётной книжки без учёта регистра.
    QVector<Student> list(qint64 groupId, const QString &search) const;
    OperationResult create(qint64 groupId, const StudentInput &input);
    OperationResult update(qint64 id, qint64 groupId, const StudentInput &input);
    OperationResult remove(qint64 id);

private:
    OperationResult validate(qint64 groupId, const StudentInput &input, Student *out) const;

    StudentRepository &m_students;
    GroupRepository &m_groups;
};

} // namespace attendance
