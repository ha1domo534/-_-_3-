#include "core/Entities.h"

namespace attendance {

QString Student::fullName() const
{
    QString result = lastName + QLatin1Char(' ') + firstName;
    if (!middleName.isEmpty()) {
        result += QLatin1Char(' ') + middleName;
    }
    return result;
}

QString Student::shortName() const
{
    QString result = lastName;
    if (!firstName.isEmpty()) {
        result += QLatin1Char(' ') + firstName.left(1) + QLatin1Char('.');
    }
    if (!middleName.isEmpty()) {
        result += QLatin1Char(' ') + middleName.left(1) + QLatin1Char('.');
    }
    return result;
}

} // namespace attendance
