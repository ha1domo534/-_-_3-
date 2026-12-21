#include "validation/InputValidator.h"

#include <QtTest>

using attendance::InputValidator;

class InputValidatorTest : public QObject
{
    Q_OBJECT

private slots:
    void personName_data()
    {
        QTest::addColumn<QString>("value");
        QTest::addColumn<bool>("expected");

        QTest::newRow("обычная фамилия") << QStringLiteral("Кучаева") << true;
        QTest::newRow("двойная фамилия") << QStringLiteral("Петров-Водкин") << true;
        QTest::newRow("буква ё") << QStringLiteral("Журавлёв") << true;
        QTest::newRow("пусто") << QString() << false;
        QTest::newRow("одна буква") << QStringLiteral("Я") << false;
        QTest::newRow("строчная первая") << QStringLiteral("кучаева") << false;
        QTest::newRow("латиница") << QStringLiteral("Kuchaeva") << false;
        QTest::newRow("цифры") << QStringLiteral("Иванов2") << false;
        QTest::newRow("тег script") << QStringLiteral("<script>alert(1)</script>") << false;
        QTest::newRow("SQL-инъекция") << QStringLiteral("Иванов'; DROP TABLE students;--") << false;
        QTest::newRow("слишком длинная") << (QStringLiteral("А") + QString(60, QChar(0x0430))) << false;
    }

    void personName()
    {
        QFETCH(QString, value);
        QFETCH(bool, expected);
        QCOMPARE(InputValidator::validatePersonName(value, QStringLiteral("Фамилия")).ok, expected);
    }

    void optionalMiddleNameMayBeEmpty()
    {
        QVERIFY(InputValidator::validatePersonName(QString(), QStringLiteral("Отчество"), false).ok);
    }

    void fullName()
    {
        QVERIFY(InputValidator::validateFullName(QStringLiteral("Кучаева Яна Вадимовна")).ok);
        QVERIFY(InputValidator::validateFullName(QStringLiteral("Кучаева Яна")).ok);
        QVERIFY(!InputValidator::validateFullName(QStringLiteral("Кучаева")).ok);
        QVERIFY(!InputValidator::validateFullName(QStringLiteral("Кучаева Яна Вадимовна Лишнее")).ok);
    }

    void teacherName()
    {
        QVERIFY(InputValidator::validateTeacherName(QStringLiteral("Архипова А. Б.")).ok);
        QVERIFY(InputValidator::validateTeacherName(QStringLiteral("Архипова А.Б.")).ok);
        QVERIFY(!InputValidator::validateTeacherName(QStringLiteral("Архипова Анастасия")).ok);
        QVERIFY(!InputValidator::validateTeacherName(QStringLiteral("<b>Архипова</b> А. Б.")).ok);
    }

    void groupCode()
    {
        QVERIFY(InputValidator::validateGroupCode(QStringLiteral("АБс-526")).ok);
        QVERIFY(InputValidator::validateGroupCode(QStringLiteral("АВТ-518")).ok);
        QVERIFY(!InputValidator::validateGroupCode(QStringLiteral("АБс526")).ok);
        QVERIFY(!InputValidator::validateGroupCode(QStringLiteral("AB-526")).ok);
        QVERIFY(!InputValidator::validateGroupCode(QStringLiteral("АБс-52600")).ok);
    }

    void recordBook()
    {
        QVERIFY(InputValidator::validateRecordBook(QStringLiteral("251001")).ok);
        QVERIFY(InputValidator::validateRecordBook(QStringLiteral("25100123")).ok);
        QVERIFY(!InputValidator::validateRecordBook(QStringLiteral("12345")).ok);
        QVERIFY(!InputValidator::validateRecordBook(QStringLiteral("123456789")).ok);
        QVERIFY(!InputValidator::validateRecordBook(QStringLiteral("25100a")).ok);
    }

    void boundedIntRejectsOverflow_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("expected");

        QTest::newRow("в диапазоне") << QStringLiteral("3") << true;
        QTest::newRow("пробелы по краям") << QStringLiteral(" 4 ") << true;
        QTest::newRow("ноль") << QStringLiteral("0") << false;
        QTest::newRow("выше максимума") << QStringLiteral("7") << false;
        QTest::newRow("отрицательное") << QStringLiteral("-1") << false;
        QTest::newRow("INT_MAX + 1") << QStringLiteral("2147483648") << false;
        QTest::newRow("20 цифр") << QStringLiteral("99999999999999999999") << false;
        QTest::newRow("дробное") << QStringLiteral("2.5") << false;
        QTest::newRow("шестнадцатеричное") << QStringLiteral("0x3") << false;
        QTest::newRow("пусто") << QString() << false;
    }

    void boundedIntRejectsOverflow()
    {
        QFETCH(QString, text);
        QFETCH(bool, expected);
        int value = -100;
        const auto result = InputValidator::parseBoundedInt(text, 1, 6, QStringLiteral("Курс"), &value);
        QCOMPARE(result.ok, expected);
        if (!expected) {
            QCOMPARE(value, -100);  // при ошибке выходное значение не изменяется
        }
    }

    void dates()
    {
        QDate date;
        QVERIFY(InputValidator::parseDate(QStringLiteral("28.11.2026"), QStringLiteral("Дата"), &date).ok);
        QCOMPARE(date, QDate(2026, 11, 28));
        QVERIFY(!InputValidator::parseDate(QStringLiteral("31.02.2026"), QStringLiteral("Дата"), &date).ok);
        QVERIFY(!InputValidator::parseDate(QStringLiteral("2026-11-28"), QStringLiteral("Дата"), &date).ok);
        QVERIFY(!InputValidator::parseDate(QStringLiteral("01.01.1999"), QStringLiteral("Дата"), &date).ok);
        QVERIFY(!InputValidator::parseDate(QStringLiteral("01.01.9999"), QStringLiteral("Дата"), &date).ok);
        QVERIFY(!InputValidator::validateDateRange(QDate(2026, 12, 1), QDate(2026, 11, 1)).ok);
    }

    void freeTextRejectsMarkupAndControlCharacters()
    {
        const QString title = QStringLiteral("Тема");
        QVERIFY(InputValidator::validateFreeText(QStringLiteral("Классы и объекты (часть 2)"), title, 200).ok);
        QVERIFY(!InputValidator::validateFreeText(QStringLiteral("<img src=x onerror=alert(1)>"), title, 200).ok);
        QVERIFY(!InputValidator::validateFreeText(QStringLiteral("строка\nвторая"), title, 200).ok);
        QVERIFY(!InputValidator::validateFreeText(QStringLiteral("abc") + QChar(0x202E) + QStringLiteral("cba"), title, 200).ok);
        QVERIFY(!InputValidator::validateFreeText(QStringLiteral("a") + QChar(0x200B) + QStringLiteral("b"), title, 200).ok);
        QVERIFY(!InputValidator::validateFreeText(QString(201, QLatin1Char('a')), title, 200).ok);
    }

    void normalizeCollapsesWhitespace()
    {
        QCOMPARE(InputValidator::normalize(QStringLiteral("  Иванов   Иван \t ")), QStringLiteral("Иванов Иван"));
    }

    void loginAndPassword()
    {
        QVERIFY(InputValidator::validateLogin(QStringLiteral("kuchaeva")).ok);
        QVERIFY(!InputValidator::validateLogin(QStringLiteral("Kuchaeva")).ok);
        QVERIFY(!InputValidator::validateLogin(QStringLiteral("ku")).ok);
        QVERIFY(!InputValidator::validateLogin(QStringLiteral("admin' OR '1'='1")).ok);

        QVERIFY(InputValidator::validatePassword(QStringLiteral("Nstu2026avtf")).ok);
        QVERIFY(!InputValidator::validatePassword(QStringLiteral("short1A")).ok);
        QVERIFY(!InputValidator::validatePassword(QStringLiteral("alllowercase1")).ok);
        QVERIFY(!InputValidator::validatePassword(QStringLiteral("NoDigitsHere")).ok);
        QVERIFY(!InputValidator::validatePassword(QStringLiteral("Пароль2026Aa")).ok);
        QVERIFY(!InputValidator::validatePassword(QStringLiteral("With space1A")).ok);
        QVERIFY(!InputValidator::validatePassword(QString(65, QLatin1Char('a')) + QStringLiteral("A1")).ok);
    }
};

QTEST_GUILESS_MAIN(InputValidatorTest)
#include "tst_inputvalidator.moc"
