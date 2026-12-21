#include "validation/InputValidator.h"

#include <QRegularExpression>

namespace attendance {

namespace {

const QRegularExpression &personNamePattern()
{
    // Кириллица, первая буква заглавная, допускается двойное имя через дефис.
    static const QRegularExpression pattern(
        QStringLiteral("^[А-ЯЁ][а-яё]+(?:-[А-ЯЁ][а-яё]+)?$"));
    return pattern;
}

const QRegularExpression &teacherNamePattern()
{
    static const QRegularExpression pattern(
        QStringLiteral("^[А-ЯЁ][а-яё]+(?:-[А-ЯЁ][а-яё]+)? [А-ЯЁ]\\. ?[А-ЯЁ]\\.$"));
    return pattern;
}

const QRegularExpression &groupCodePattern()
{
    // АБс-526, АВТ-418, ПМ-41
    static const QRegularExpression pattern(
        QStringLiteral("^[А-ЯЁ]{1,4}[а-яё]{0,2}-[0-9]{2,3}$"));
    return pattern;
}

const QRegularExpression &recordBookPattern()
{
    static const QRegularExpression pattern(QStringLiteral("^[0-9]{6,8}$"));
    return pattern;
}

const QRegularExpression &disciplinePattern()
{
    static const QRegularExpression pattern(
        QStringLiteral("^[А-ЯЁа-яёA-Za-z][А-ЯЁа-яёA-Za-z0-9 ,.()+#-]*$"));
    return pattern;
}

const QRegularExpression &loginPattern()
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z][a-z0-9_.]{2,31}$"));
    return pattern;
}

const QRegularExpression &digitsPattern()
{
    static const QRegularExpression pattern(QStringLiteral("^-?[0-9]+$"));
    return pattern;
}

const QRegularExpression &datePattern()
{
    static const QRegularExpression pattern(QStringLiteral("^[0-9]{2}\\.[0-9]{2}\\.[0-9]{4}$"));
    return pattern;
}

bool isForbiddenCodePoint(char32_t codePoint)
{
    if (codePoint < 0x20 || codePoint == 0x7F) {
        return true;  // управляющие символы, включая перевод строки и табуляцию
    }
    if (codePoint >= 0x80 && codePoint <= 0x9F) {
        return true;  // управляющие символы C1
    }
    if (codePoint == U'<' || codePoint == U'>') {
        return true;  // защита от вставки разметки
    }
    if ((codePoint >= 0x200B && codePoint <= 0x200F)      // нулевая ширина, LRM/RLM
        || (codePoint >= 0x202A && codePoint <= 0x202E)   // встраивание и смена направления
        || (codePoint >= 0x2066 && codePoint <= 0x2069)   // изоляция направления
        || codePoint == 0xFEFF) {                         // BOM
        return true;
    }
    return false;
}

} // namespace

ValidationResult ValidationResult::valid()
{
    return {};
}

ValidationResult ValidationResult::invalid(const QString &message)
{
    return {false, message};
}

QString InputValidator::normalize(const QString &value)
{
    return value.simplified();
}

bool InputValidator::containsForbiddenCharacters(const QString &value)
{
    const auto codePoints = value.toUcs4();
    for (const char32_t codePoint : codePoints) {
        if (isForbiddenCodePoint(codePoint)) {
            return true;
        }
    }
    return false;
}

ValidationResult InputValidator::validatePersonName(const QString &value, const QString &fieldTitle,
                                                    bool required)
{
    if (value.isEmpty()) {
        return required ? ValidationResult::invalid(QStringLiteral("Поле «%1» обязательно для заполнения").arg(fieldTitle))
                        : ValidationResult::valid();
    }
    if (value.size() > kMaxNameLength) {
        return ValidationResult::invalid(
            QStringLiteral("Поле «%1» длиннее %2 символов").arg(fieldTitle).arg(kMaxNameLength));
    }
    if (value.size() < 2) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1» слишком короткое").arg(fieldTitle));
    }
    if (!personNamePattern().match(value).hasMatch()) {
        return ValidationResult::invalid(
            QStringLiteral("Поле «%1»: только русские буквы, первая заглавная, допускается дефис")
                .arg(fieldTitle));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateFullName(const QString &value)
{
    if (value.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Укажите ФИО"));
    }
    if (value.size() > kMaxFullNameLength) {
        return ValidationResult::invalid(
            QStringLiteral("ФИО длиннее %1 символов").arg(kMaxFullNameLength));
    }
    const QStringList parts = value.split(QLatin1Char(' '));
    if (parts.size() < 2 || parts.size() > 3) {
        return ValidationResult::invalid(QStringLiteral("ФИО: фамилия, имя и, при наличии, отчество через пробел"));
    }
    for (const QString &part : parts) {
        if (!personNamePattern().match(part).hasMatch()) {
            return ValidationResult::invalid(
                QStringLiteral("ФИО: только русские буквы, каждое слово с заглавной"));
        }
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateTeacherName(const QString &value)
{
    if (value.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Укажите преподавателя"));
    }
    if (value.size() > kMaxNameLength) {
        return ValidationResult::invalid(
            QStringLiteral("Имя преподавателя длиннее %1 символов").arg(kMaxNameLength));
    }
    if (!teacherNamePattern().match(value).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Преподаватель в формате «Фамилия И. О.»"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateGroupCode(const QString &value)
{
    if (value.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Укажите шифр группы"));
    }
    if (value.size() > kMaxGroupCodeLength) {
        return ValidationResult::invalid(
            QStringLiteral("Шифр группы длиннее %1 символов").arg(kMaxGroupCodeLength));
    }
    if (!groupCodePattern().match(value).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Шифр группы в формате «АБс-526»"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateRecordBook(const QString &value)
{
    if (value.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Укажите номер зачётной книжки"));
    }
    if (!recordBookPattern().match(value).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Номер зачётной книжки: от 6 до 8 цифр"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateDisciplineName(const QString &value)
{
    if (value.size() < 2) {
        return ValidationResult::invalid(QStringLiteral("Укажите название дисциплины"));
    }
    if (value.size() > kMaxDisciplineLength) {
        return ValidationResult::invalid(
            QStringLiteral("Название дисциплины длиннее %1 символов").arg(kMaxDisciplineLength));
    }
    if (containsForbiddenCharacters(value) || !disciplinePattern().match(value).hasMatch()) {
        return ValidationResult::invalid(
            QStringLiteral("Название дисциплины: буквы, цифры, пробел и символы , . ( ) + # -"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateFreeText(const QString &value, const QString &fieldTitle,
                                                  int maxLength, bool required)
{
    if (value.isEmpty()) {
        return required ? ValidationResult::invalid(QStringLiteral("Поле «%1» обязательно для заполнения").arg(fieldTitle))
                        : ValidationResult::valid();
    }
    if (value.size() > maxLength) {
        return ValidationResult::invalid(
            QStringLiteral("Поле «%1» длиннее %2 символов").arg(fieldTitle).arg(maxLength));
    }
    if (containsForbiddenCharacters(value)) {
        return ValidationResult::invalid(
            QStringLiteral("Поле «%1» содержит недопустимые символы").arg(fieldTitle));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateLogin(const QString &value)
{
    if (value.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Укажите логин"));
    }
    if (!loginPattern().match(value).hasMatch()) {
        return ValidationResult::invalid(
            QStringLiteral("Логин: 3–32 символа, строчные латинские буквы, цифры, «_» и «.», начинается с буквы"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validatePassword(const QString &value)
{
    if (value.size() < kMinPasswordLength || value.size() > kMaxPasswordLength) {
        return ValidationResult::invalid(QStringLiteral("Пароль: от %1 до %2 символов")
                                             .arg(kMinPasswordLength)
                                             .arg(kMaxPasswordLength));
    }
    bool hasLower = false;
    bool hasUpper = false;
    bool hasDigit = false;
    for (const QChar ch : value) {
        const ushort code = ch.unicode();
        if (code < 0x21 || code > 0x7E) {
            return ValidationResult::invalid(
                QStringLiteral("Пароль: только латинские буквы, цифры и знаки, без пробелов"));
        }
        hasLower = hasLower || (code >= 'a' && code <= 'z');
        hasUpper = hasUpper || (code >= 'A' && code <= 'Z');
        hasDigit = hasDigit || (code >= '0' && code <= '9');
    }
    if (!hasLower || !hasUpper || !hasDigit) {
        return ValidationResult::invalid(
            QStringLiteral("Пароль должен содержать строчную и заглавную букву и цифру"));
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::parseBoundedInt(const QString &text, int minValue, int maxValue,
                                                 const QString &fieldTitle, int *out)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1» обязательно для заполнения").arg(fieldTitle));
    }
    if (!digitsPattern().match(trimmed).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1»: введите целое число").arg(fieldTitle));
    }
    const qsizetype digitCount = trimmed.startsWith(QLatin1Char('-')) ? trimmed.size() - 1 : trimmed.size();
    bool converted = false;
    const qlonglong value = digitCount <= kMaxNumberDigits ? trimmed.toLongLong(&converted) : 0;
    if (!converted || value < minValue || value > maxValue) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1»: допустимо значение от %2 до %3")
                                             .arg(fieldTitle)
                                             .arg(minValue)
                                             .arg(maxValue));
    }
    if (out != nullptr) {
        *out = static_cast<int>(value);
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::parseDate(const QString &text, const QString &fieldTitle, QDate *out)
{
    const QString trimmed = text.trimmed();
    if (!datePattern().match(trimmed).hasMatch()) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1»: дата в формате ДД.ММ.ГГГГ").arg(fieldTitle));
    }
    const QDate date = QDate::fromString(trimmed, QStringLiteral("dd.MM.yyyy"));
    if (!date.isValid()) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1»: такой даты не существует").arg(fieldTitle));
    }
    const QDate minDate(2000, 1, 1);
    const QDate maxDate = QDate::currentDate().addYears(1);
    if (date < minDate || date > maxDate) {
        return ValidationResult::invalid(QStringLiteral("Поле «%1»: дата вне диапазона %2 – %3")
                                             .arg(fieldTitle,
                                                  minDate.toString(QStringLiteral("dd.MM.yyyy")),
                                                  maxDate.toString(QStringLiteral("dd.MM.yyyy"))));
    }
    if (out != nullptr) {
        *out = date;
    }
    return ValidationResult::valid();
}

ValidationResult InputValidator::validateDateRange(const QDate &from, const QDate &to)
{
    if (from > to) {
        return ValidationResult::invalid(QStringLiteral("Начало периода позже его окончания"));
    }
    return ValidationResult::valid();
}

} // namespace attendance
