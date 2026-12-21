#include "core/SessionContext.h"
#include "database/DatabaseManager.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/AuditRepository.h"
#include "repositories/DisciplineRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "repositories/StudentRepository.h"
#include "repositories/UserRepository.h"
#include "services/AuthService.h"
#include "services/CsvExporter.h"
#include "services/GroupService.h"
#include "services/JournalService.h"
#include "services/PasswordHasher.h"
#include "services/StatisticsService.h"
#include "services/StudentService.h"

#include <QTemporaryDir>
#include <QtTest>

using namespace attendance;

namespace {
const QString kAdminPassword = QStringLiteral("Nstu2026avtf");
const QString kTeacherPassword = QStringLiteral("Prepod2026zi");
}

class ServiceTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<DatabaseManager> m_db;
    std::unique_ptr<UserRepository> m_users;
    std::unique_ptr<AuditRepository> m_audit;
    std::unique_ptr<GroupRepository> m_groups;
    std::unique_ptr<StudentRepository> m_students;
    std::unique_ptr<DisciplineRepository> m_disciplines;
    std::unique_ptr<LessonRepository> m_lessons;
    std::unique_ptr<AttendanceRepository> m_attendance;
    SessionContext m_session;
    QDateTime m_now;
    std::unique_ptr<AuthService> m_auth;
    int m_counter = 0;

private slots:
    void init()
    {
        m_db = std::make_unique<DatabaseManager>(QStringLiteral("services_%1").arg(++m_counter));
        QVERIFY(m_db->open(QStringLiteral(":memory:")));
        m_users = std::make_unique<UserRepository>(*m_db);
        m_audit = std::make_unique<AuditRepository>(*m_db);
        m_groups = std::make_unique<GroupRepository>(*m_db);
        m_students = std::make_unique<StudentRepository>(*m_db);
        m_disciplines = std::make_unique<DisciplineRepository>(*m_db);
        m_lessons = std::make_unique<LessonRepository>(*m_db);
        m_attendance = std::make_unique<AttendanceRepository>(*m_db);
        m_session.signOut();
        m_now = QDateTime(QDate(2026, 11, 28), QTime(10, 0));
        // Меньше итераций PBKDF2, чтобы тесты выполнялись быстро.
        m_auth = std::make_unique<AuthService>(*m_users, *m_audit, m_session, PasswordHasher(1000),
                                               [this] { return m_now; });
        QVERIFY(m_auth->createInitialAdministrator(QStringLiteral("kuchaeva"),
                                                   QStringLiteral("Кучаева Яна Вадимовна"),
                                                   kAdminPassword, kAdminPassword).ok);
    }

    void cleanup()
    {
        m_auth.reset();
        m_attendance.reset();
        m_lessons.reset();
        m_disciplines.reset();
        m_students.reset();
        m_groups.reset();
        m_audit.reset();
        m_users.reset();
        m_db.reset();
    }

    void passwordHashIsSaltedAndVerifiable()
    {
        PasswordHasher hasher(1000);
        const QByteArray saltA = hasher.generateSalt();
        const QByteArray saltB = hasher.generateSalt();
        QCOMPARE(saltA.size(), PasswordHasher::kSaltLength);
        QVERIFY(saltA != saltB);
        const QByteArray hashA = hasher.hash(kAdminPassword, saltA);
        QCOMPARE(hashA.size(), PasswordHasher::kHashLength);
        QVERIFY(hashA != hasher.hash(kAdminPassword, saltB));
        QVERIFY(hasher.verify(kAdminPassword, saltA, hashA));
        QVERIFY(!hasher.verify(QStringLiteral("nstu2026avtf"), saltA, hashA));
    }

    void initialSetupRunsOnlyOnce()
    {
        QVERIFY(!m_auth->needsInitialSetup());
        QVERIFY(!m_auth->createInitialAdministrator(QStringLiteral("intruder"), QStringLiteral("Злоумышленник Иван"),
                                                    kAdminPassword, kAdminPassword).ok);
    }

    void loginErrorDoesNotRevealAccountExistence()
    {
        const auto unknown = m_auth->login(QStringLiteral("nobody"), kAdminPassword);
        const auto wrong = m_auth->login(QStringLiteral("kuchaeva"), QStringLiteral("Wrong2026pass"));
        QVERIFY(!unknown.ok);
        QVERIFY(!wrong.ok);
        QCOMPARE(unknown.message, wrong.message);
        QVERIFY(!m_session.isAuthenticated());
        QVERIFY(m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword).ok);
        QVERIFY(m_session.hasRole(UserRole::Administrator));
    }

    void accountIsLockedAfterFiveFailures()
    {
        for (int i = 0; i < AuthService::kMaxFailedAttempts; ++i) {
            QVERIFY(!m_auth->login(QStringLiteral("kuchaeva"), QStringLiteral("Wrong2026pass")).ok);
        }
        // Во время блокировки не подходит даже верный пароль.
        const auto locked = m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword);
        QVERIFY(!locked.ok);
        QVERIFY(locked.message.contains(QStringLiteral("заблокирован")));

        m_now = m_now.addSecs(AuthService::kLockSeconds + 1);
        QVERIFY(m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword).ok);
    }

    void teacherCannotManageCatalogs()
    {
        QVERIFY(m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword).ok);
        QVERIFY(m_auth->createUser(QStringLiteral("arkhipova"), QStringLiteral("Архипова Анастасия Борисовна"),
                                   kTeacherPassword, kTeacherPassword, QStringLiteral("teacher")).ok);
        m_auth->logout();
        QVERIFY(m_auth->login(QStringLiteral("arkhipova"), kTeacherPassword).ok);

        GroupService groups(*m_groups, *m_audit, m_session);
        const auto denied = groups.create(QStringLiteral("АБс-526"), QStringLiteral("2"), QStringLiteral("АВТФ"));
        QVERIFY(!denied.ok);
        QVERIFY(m_groups->findAll().isEmpty());
        QVERIFY(!m_auth->createUser(QStringLiteral("hacker"), QStringLiteral("Хакеров Иван"), kTeacherPassword,
                                    kTeacherPassword, QStringLiteral("admin")).ok);
    }

    void unauthenticatedCallsAreRejected()
    {
        GroupService groups(*m_groups, *m_audit, m_session);
        QVERIFY(!groups.create(QStringLiteral("АБс-526"), QStringLiteral("2"), QStringLiteral("АВТФ")).ok);
        QVERIFY(groups.list().isEmpty());
    }

    void lastAdministratorCannotBeRemoved()
    {
        QVERIFY(m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword).ok);
        const auto self = m_auth->removeUser(m_session.userId());
        QVERIFY(!self.ok);
    }

    void journalRejectsMarksForStudentsOfAnotherGroup()
    {
        QVERIFY(m_auth->login(QStringLiteral("kuchaeva"), kAdminPassword).ok);
        GroupService groups(*m_groups, *m_audit, m_session);
        StudentService students(*m_students, *m_groups, *m_audit, m_session);
        const qint64 groupA = groups.create(QStringLiteral("АБс-526"), QStringLiteral("2"), QStringLiteral("АВТФ")).id;
        const qint64 groupB = groups.create(QStringLiteral("АБс-527"), QStringLiteral("2"), QStringLiteral("АВТФ")).id;
        const qint64 own = students.create(groupA, {QStringLiteral("Иванов"), QStringLiteral("Иван"), {},
                                                    QStringLiteral("251001")}).id;
        const qint64 foreign = students.create(groupB, {QStringLiteral("Петров"), QStringLiteral("Пётр"), {},
                                                        QStringLiteral("251002")}).id;
        QVERIFY(own > 0 && foreign > 0);

        Discipline discipline;
        discipline.name = QStringLiteral("Физика");
        discipline.teacherName = QStringLiteral("Дьяченко В. Ю.");
        discipline.plannedHours = 108;
        const qint64 disciplineId = m_disciplines->insert(discipline).value_or(0);

        JournalService journal(*m_db, *m_lessons, *m_attendance, *m_groups, *m_disciplines, *m_audit, m_session);
        const auto badDate = journal.createLesson(groupA, disciplineId,
                                                  {QStringLiteral("31.02.2026"), QStringLiteral("1"),
                                                   QStringLiteral("lecture"), {}});
        QVERIFY(!badDate.ok);
        QCOMPARE(badDate.field, QStringLiteral("date"));

        const auto lesson = journal.createLesson(groupA, disciplineId,
                                                 {QStringLiteral("27.11.2026"), QStringLiteral("2"),
                                                  QStringLiteral("lecture"), QStringLiteral("Кинематика")});
        QVERIFY(lesson.ok);

        AttendanceMark ownMark;
        ownMark.studentId = own;
        AttendanceMark foreignMark;
        foreignMark.studentId = foreign;
        QVERIFY(!journal.saveSheet(lesson.id, {ownMark, foreignMark}).ok);

        AttendanceMark xssNote = ownMark;
        xssNote.note = QStringLiteral("<script>alert(1)</script>");
        QVERIFY(!journal.saveSheet(lesson.id, {xssNote}).ok);

        QVERIFY(journal.saveSheet(lesson.id, {ownMark}).ok);
    }

    void attendancePercentExcludesExcusedAbsences()
    {
        StudentStatistics row;
        row.totalMarks = 10;
        row.present = 6;
        row.late = 1;
        row.absent = 1;
        row.excused = 2;
        QCOMPARE(StatisticsService::attendancePercent(row), 87.5);  // (6 + 1) / (10 − 2)

        StudentStatistics onlyExcused;
        onlyExcused.totalMarks = 2;
        onlyExcused.excused = 2;
        QCOMPARE(StatisticsService::attendancePercent(onlyExcused), 100.0);
    }

    void csvEscapingPreventsFormulaInjection()
    {
        QCOMPARE(CsvExporter::escapeField(QStringLiteral("Иванов")), QStringLiteral("Иванов"));
        QCOMPARE(CsvExporter::escapeField(QStringLiteral("=HYPERLINK(\"x\")")),
                 QStringLiteral("\"'=HYPERLINK(\"\"x\"\")\""));
        QCOMPARE(CsvExporter::escapeField(QStringLiteral("+7")), QStringLiteral("'+7"));
        QCOMPARE(CsvExporter::escapeField(QStringLiteral("a;b")), QStringLiteral("\"a;b\""));

        const QString name = CsvExporter::buildFileName(QStringLiteral("../../etc/passwd"), m_now);
        QVERIFY(!name.contains(QLatin1Char('/')));
        QVERIFY(!name.contains(QStringLiteral("..")));

        QTemporaryDir dir;
        QString error;
        const QString path = dir.filePath(QStringLiteral("out.csv"));
        QVERIFY(CsvExporter::write(path, {QStringLiteral("ФИО")}, {{QStringLiteral("Иванов")}}, &error));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().startsWith("\xEF\xBB\xBF"));
    }
};

QTEST_GUILESS_MAIN(ServiceTest)
#include "tst_services.moc"
