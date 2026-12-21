#pragma once

#include <QDate>
#include <QString>

namespace attendance {

struct ValidationResult {
    bool ok = true;
    QString message;

    static ValidationResult valid();
    static ValidationResult invalid(const QString &message);
};

// Проверка всех данных, поступающих от пользователя.
// Интерфейс ограничивает ввод, но окончательная проверка выполняется здесь:
// данным из QML сервисы не доверяют.
class InputValidator
{
public:
    static constexpr int kMaxNameLength = 50;
    static constexpr int kMaxFullNameLength = 100;
    static constexpr int kMaxGroupCodeLength = 12;
    static constexpr int kMaxDisciplineLength = 100;
    static constexpr int kMaxTopicLength = 200;
    static constexpr int kMaxNoteLength = 100;
    static constexpr int kMinPasswordLength = 8;
    static constexpr int kMaxPasswordLength = 64;
    static constexpr int kMaxNumberDigits = 9;  // гарантирует отсутствие переполнения int
    static constexpr int kMinCourse = 1;
    static constexpr int kMaxCourse = 6;
    static constexpr int kMinPair = 1;
    static constexpr int kMaxPair = 7;
    static constexpr int kMaxPlannedHours = 500;

    // Удаляет пробелы по краям и схлопывает повторяющиеся пробелы.
    static QString normalize(const QString &value);

    // Управляющие символы, угловые скобки, символы нулевой ширины
    // и символы смены направления текста.
    static bool containsForbiddenCharacters(const QString &value);

    static ValidationResult validatePersonName(const QString &value, const QString &fieldTitle,
                                               bool required = true);
    static ValidationResult validateFullName(const QString &value);
    static ValidationResult validateTeacherName(const QString &value);
    static ValidationResult validateGroupCode(const QString &value);
    static ValidationResult validateRecordBook(const QString &value);
    static ValidationResult validateDisciplineName(const QString &value);
    static ValidationResult validateFreeText(const QString &value, const QString &fieldTitle,
                                             int maxLength, bool required = false);
    static ValidationResult validateLogin(const QString &value);
    static ValidationResult validatePassword(const QString &value);

    // Разбор целого числа из строки с проверкой диапазона.
    // Числа длиннее kMaxNumberDigits отклоняются до преобразования.
    static ValidationResult parseBoundedInt(const QString &text, int minValue, int maxValue,
                                            const QString &fieldTitle, int *out);

    // Дата в формате ДД.ММ.ГГГГ в пределах [01.01.2000; сегодня + 1 год].
    static ValidationResult parseDate(const QString &text, const QString &fieldTitle, QDate *out);
    static ValidationResult validateDateRange(const QDate &from, const QDate &to);
};

} // namespace attendance
