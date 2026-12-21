#include "app/Application.h"

#include "controllers/AuthController.h"
#include "controllers/DisciplineController.h"
#include "controllers/GroupController.h"
#include "controllers/JournalController.h"
#include "controllers/StatisticsController.h"
#include "controllers/StudentController.h"
#include "controllers/UserController.h"
#include "core/SessionContext.h"
#include "database/DatabaseManager.h"
#include "database/DemoDataSeeder.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/AuditRepository.h"
#include "repositories/DisciplineRepository.h"
#include "repositories/GroupRepository.h"
#include "repositories/LessonRepository.h"
#include "repositories/StudentRepository.h"
#include "repositories/UserRepository.h"
#include "services/AuthService.h"
#include "services/DisciplineService.h"
#include "services/GroupService.h"
#include "services/JournalService.h"
#include "services/StatisticsService.h"
#include "services/StudentService.h"

#include <QQmlEngine>

namespace attendance {

namespace {
const char *const kBackendUri = "Attendance.Backend";
}

Application::Application(QObject *parent)
    : QObject(parent)
    , m_database(std::make_unique<DatabaseManager>())
    , m_session(std::make_unique<SessionContext>())
{
}

Application::~Application() = default;

bool Application::initialize(const QString &databasePath, QString *error)
{
    if (!m_database->open(databasePath)) {
        if (error != nullptr) {
            *error = m_database->lastError();
        }
        return false;
    }

    if (DemoDataSeeder::isRequested()) {
        DemoDataSeeder seeder(*m_database);
        QString seedError;
        const QDate today(2026, 11, 27);
        const QDate semesterStart(today.month() >= 9 ? today.year() : today.year() - 1, 9, 1);
        if (!seeder.seedIfEmpty(semesterStart, today, &seedError)) {
            if (error != nullptr) {
                *error = seedError;
            }
            return false;
        }
    }

    m_groupRepository = std::make_unique<GroupRepository>(*m_database);
    m_studentRepository = std::make_unique<StudentRepository>(*m_database);
    m_disciplineRepository = std::make_unique<DisciplineRepository>(*m_database);
    m_lessonRepository = std::make_unique<LessonRepository>(*m_database);
    m_attendanceRepository = std::make_unique<AttendanceRepository>(*m_database);
    m_userRepository = std::make_unique<UserRepository>(*m_database);
    m_auditRepository = std::make_unique<AuditRepository>(*m_database);

    m_authService = std::make_unique<AuthService>(*m_userRepository, *m_auditRepository, *m_session);
    m_groupService = std::make_unique<GroupService>(*m_groupRepository, *m_auditRepository, *m_session);
    m_studentService = std::make_unique<StudentService>(*m_studentRepository, *m_groupRepository,
                                                        *m_auditRepository, *m_session);
    m_disciplineService = std::make_unique<DisciplineService>(*m_disciplineRepository, *m_auditRepository,
                                                              *m_session);
    m_journalService = std::make_unique<JournalService>(*m_database, *m_lessonRepository, *m_attendanceRepository,
                                                        *m_groupRepository, *m_disciplineRepository,
                                                        *m_auditRepository, *m_session);
    m_statisticsService = std::make_unique<StatisticsService>(*m_attendanceRepository, *m_lessonRepository,
                                                              *m_groupRepository, *m_auditRepository, *m_session);

    m_authController = new AuthController(*m_authService, *m_session, this);
    m_groupController = new GroupController(*m_groupService, this);
    m_studentController = new StudentController(*m_studentService, this);
    m_disciplineController = new DisciplineController(*m_disciplineService, this);
    m_journalController = new JournalController(*m_journalService, this);
    m_statisticsController = new StatisticsController(*m_statisticsService, *m_disciplineService, this);
    m_userController = new UserController(*m_authService, *m_auditRepository, *m_session, this);

    connectControllers();
    return true;
}

void Application::registerQmlSingletons()
{
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "AuthController", m_authController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "GroupController", m_groupController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "StudentController", m_studentController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "DisciplineController", m_disciplineController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "JournalController", m_journalController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "StatisticsController", m_statisticsController);
    qmlRegisterSingletonInstance(kBackendUri, 1, 0, "UserController", m_userController);
}

DatabaseManager &Application::database()
{
    return *m_database;
}

AuthController *Application::authController() const { return m_authController; }
GroupController *Application::groupController() const { return m_groupController; }
StudentController *Application::studentController() const { return m_studentController; }
DisciplineController *Application::disciplineController() const { return m_disciplineController; }
JournalController *Application::journalController() const { return m_journalController; }
StatisticsController *Application::statisticsController() const { return m_statisticsController; }
UserController *Application::userController() const { return m_userController; }

void Application::connectControllers()
{
    connect(m_authController, &AuthController::sessionStarted, this, &Application::refreshAll);
    connect(m_authController, &AuthController::sessionEnded, this, &Application::resetAll);

    // Изменение справочников обновляет зависимые списки на других экранах.
    connect(m_groupController, &GroupController::groupsChanged, m_studentController, &StudentController::refresh);
    connect(m_studentController, &StudentController::studentsChanged, m_groupController, &GroupController::refresh);
    connect(m_disciplineController, &DisciplineController::disciplinesChanged, m_statisticsController,
            &StatisticsController::refreshOptions);
}

void Application::refreshAll()
{
    m_groupController->refresh();
    m_studentController->refresh();
    m_disciplineController->refresh();
    m_statisticsController->refreshOptions();
    m_userController->refresh();
    m_userController->refreshAudit();
}

void Application::resetAll()
{
    m_journalController->reset();
    m_statisticsController->reset();
    m_studentController->setSearchText(QString());
    m_studentController->setGroupFilter(0);
    refreshAll();  // после выхода сервисы вернут пустые списки
}

} // namespace attendance
