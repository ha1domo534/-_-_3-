// Снимки экранов для раздела «Контрольный пример».
// Запуск: attendance_screenshots <каталог для PNG>

#include "app/Application.h"
#include "controllers/AuthController.h"
#include "controllers/JournalController.h"
#include "models/AttendanceSheetModel.h"

#include <QDir>
#include <QEventLoop>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTimer>

#include <cstdio>

namespace {

QObject *findByName(QObject *root, const QString &name)
{
    if (root == nullptr) {
        return nullptr;
    }
    if (root->objectName() == name) {
        return root;
    }
    if (auto *item = qobject_cast<QQuickItem *>(root)) {
        for (QQuickItem *child : item->childItems()) {
            if (QObject *found = findByName(child, name)) {
                return found;
            }
        }
    }
    for (QObject *child : root->children()) {
        if (QObject *found = findByName(child, name)) {
            return found;
        }
    }
    return nullptr;
}

class Driver
{
public:
    Driver(QQuickWindow *window, QString outputDir)
        : m_window(window)
        , m_outputDir(std::move(outputDir))
    {
    }

    void wait(int ms = 350)
    {
        QEventLoop loop;
        QTimer::singleShot(ms, &loop, &QEventLoop::quit);
        loop.exec();
    }

    QObject *object(const QString &name)
    {
        QObject *found = findByName(m_window->contentItem(), name);
        if (found == nullptr) {
            std::fprintf(stderr, "object not found: %s\n", qPrintable(name));
        }
        return found;
    }

    void setText(const QString &name, const QString &text)
    {
        if (QObject *field = object(name)) {
            field->setProperty("text", text);
        }
    }

    void click(const QString &name)
    {
        if (QObject *button = object(name)) {
            QMetaObject::invokeMethod(button, "clicked");
        }
        wait(150);
    }

    void call(const QString &name, const char *method, const QVariant &argument = QVariant())
    {
        QObject *target = object(name);
        if (target == nullptr) {
            return;
        }
        if (argument.isValid()) {
            QMetaObject::invokeMethod(target, method, Q_ARG(QVariant, argument));
        } else {
            QMetaObject::invokeMethod(target, method);
        }
        wait(150);
    }

    void shot(const QString &fileName)
    {
        wait();
        const QImage image = m_window->grabWindow();
        const QString path = QDir(m_outputDir).filePath(fileName + QStringLiteral(".png"));
        std::printf("%s %s\n", image.save(path) ? "saved" : "FAILED", qPrintable(path));
    }

private:
    QQuickWindow *m_window;
    QString m_outputDir;
};

} // namespace

int main(int argc, char *argv[])
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: attendance_screenshots <output dir>\n");
        return 2;
    }

    QTemporaryDir workDir;
    qputenv("ATTENDANCE_DB_PATH", QDir(workDir.path()).filePath(QStringLiteral("shots.db")).toLocal8Bit());
    // Относительный путь: в сообщении о выгрузке виден каталог data/exports, как в Docker.
    qputenv("ATTENDANCE_EXPORT_DIR", "data/exports");
    qputenv("ATTENDANCE_DEMO_DATA", "1");

    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("NSTU"));
    QGuiApplication::setApplicationName(QStringLiteral("AttendanceTracker"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    const QString outputDir = QString::fromLocal8Bit(argv[1]);
    QDir().mkpath(outputDir);

    attendance::Application application;
    QString error;
    if (!application.initialize(QString::fromLocal8Bit(qgetenv("ATTENDANCE_DB_PATH")), &error)) {
        std::fprintf(stderr, "init failed: %s\n", qPrintable(error));
        return 1;
    }
    application.registerQmlSingletons();

    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    window->resize(1366, 820);

    Driver driver(window, outputDir);
    auto *auth = application.authController();
    auto *journal = application.journalController();
    auto *sheet = qobject_cast<attendance::AttendanceSheetModel *>(journal->sheetModel());

    // 1. Первичная настройка: пустая форма и ошибки проверки.
    driver.shot(QStringLiteral("01_setup"));
    driver.setText(QStringLiteral("setupLogin"), QStringLiteral("kuchaeva"));
    driver.setText(QStringLiteral("setupFullName"), QStringLiteral("Кучаева Яна Вадимовна"));
    driver.setText(QStringLiteral("setupPassword"), QStringLiteral("12345"));
    driver.setText(QStringLiteral("setupConfirmation"), QStringLiteral("12345"));
    driver.click(QStringLiteral("setupButton"));
    driver.shot(QStringLiteral("02_setup_validation"));

    driver.setText(QStringLiteral("setupPassword"), QStringLiteral("Nstu2026avtf"));
    driver.setText(QStringLiteral("setupConfirmation"), QStringLiteral("Nstu2026avtf"));
    driver.click(QStringLiteral("setupButton"));
    driver.wait(500);

    // 2. Вход: форма и неверный пароль.
    auth->logout();
    driver.wait(300);
    driver.shot(QStringLiteral("03_login"));
    driver.setText(QStringLiteral("loginField"), QStringLiteral("kuchaeva"));
    driver.setText(QStringLiteral("passwordField"), QStringLiteral("wrongpass1"));
    driver.click(QStringLiteral("loginButton"));
    driver.shot(QStringLiteral("04_login_error"));
    driver.setText(QStringLiteral("passwordField"), QStringLiteral("Nstu2026avtf"));
    driver.click(QStringLiteral("loginButton"));
    driver.wait(500);

    // 3. Журнал: группа АБс-526, дисциплина «Программирование».
    if (QObject *combo = driver.object(QStringLiteral("journalDisciplineCombo"))) {
        combo->setProperty("currentIndex", 4);
    }
    driver.call(QStringLiteral("journalPage"), "reloadLessons");
    auto *lessons = journal->lessonModel();
    if (lessons->rowCount() > 1) {
        journal->openLesson(lessons->data(lessons->index(1, 0), Qt::UserRole + 1).toLongLong());
    }
    driver.setText(QStringLiteral("lessonDateField"), QStringLiteral("28.11.2026"));
    driver.shot(QStringLiteral("05_journal"));

    // 4. Новое занятие: ошибка даты, затем корректное добавление и сохранение.
    driver.setText(QStringLiteral("lessonDateField"), QStringLiteral("31.02.2026"));
    driver.click(QStringLiteral("createLessonButton"));
    driver.shot(QStringLiteral("06_lesson_validation"));

    driver.setText(QStringLiteral("lessonDateField"), QStringLiteral("28.11.2026"));
    driver.setText(QStringLiteral("lessonTopicField"), QStringLiteral("Итоговое тестирование по разделу ООП"));
    driver.click(QStringLiteral("createLessonButton"));
    sheet->setStatus(2, QStringLiteral("absent"));
    sheet->setStatus(5, QStringLiteral("late"));
    sheet->setStatus(9, QStringLiteral("excused"));
    sheet->setNote(9, QStringLiteral("Справка"));
    sheet->setStatus(12, QStringLiteral("absent"));
    driver.shot(QStringLiteral("07_new_lesson"));
    driver.click(QStringLiteral("saveSheetButton"));
    driver.shot(QStringLiteral("08_sheet_saved"));

    // 5. Студенты: список и попытка ввести разметку вместо фамилии.
    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("students"));
    driver.shot(QStringLiteral("09_students"));
    driver.setText(QStringLiteral("studentLastName"), QStringLiteral("<script>alert(1)</script>"));
    driver.setText(QStringLiteral("studentFirstName"), QStringLiteral("Иван"));
    driver.setText(QStringLiteral("studentRecordBook"), QStringLiteral("251001"));
    driver.click(QStringLiteral("studentSaveButton"));
    driver.shot(QStringLiteral("10_student_validation"));

    // 6. Группы: переполнение числового поля.
    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("groups"));
    driver.setText(QStringLiteral("groupCodeField"), QStringLiteral("АБс-528"));
    driver.setText(QStringLiteral("groupCourseField"), QStringLiteral("99999999999999999999"));
    driver.click(QStringLiteral("groupSaveButton"));
    driver.shot(QStringLiteral("11_group_validation"));

    // 7. Дисциплины.
    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("disciplines"));
    driver.shot(QStringLiteral("12_disciplines"));

    // 8. Статистика по программированию и выгрузка.
    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("statistics"));
    if (QObject *combo = driver.object(QStringLiteral("statsDisciplineCombo"))) {
        combo->setProperty("currentIndex", 5);
    }
    driver.setText(QStringLiteral("statsFromField"), QStringLiteral("01.09.2026"));
    driver.setText(QStringLiteral("statsToField"), QStringLiteral("28.11.2026"));
    driver.click(QStringLiteral("statsBuildButton"));
    driver.shot(QStringLiteral("13_statistics"));
    driver.click(QStringLiteral("statsExportButton"));
    driver.shot(QStringLiteral("14_export"));

    // 9. Пользователи и журнал действий.
    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("users"));
    driver.setText(QStringLiteral("userLoginField"), QStringLiteral("arkhipova"));
    driver.setText(QStringLiteral("userNameField"), QStringLiteral("Архипова Анастасия Борисовна"));
    driver.setText(QStringLiteral("userPasswordField"), QStringLiteral("Prepod2026zi"));
    driver.setText(QStringLiteral("userConfirmField"), QStringLiteral("Prepod2026zi"));
    driver.click(QStringLiteral("userCreateButton"));
    driver.shot(QStringLiteral("15_users"));

    driver.call(QStringLiteral("mainShell"), "navigateTo", QStringLiteral("audit"));
    driver.shot(QStringLiteral("16_audit"));

    return 0;
}
