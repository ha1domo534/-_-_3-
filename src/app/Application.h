#pragma once

#include <QObject>
#include <QString>

#include <memory>

namespace attendance {

class DatabaseManager;
class SessionContext;
class GroupRepository;
class StudentRepository;
class DisciplineRepository;
class LessonRepository;
class AttendanceRepository;
class UserRepository;
class AuditRepository;
class AuthService;
class GroupService;
class StudentService;
class DisciplineService;
class JournalService;
class StatisticsService;
class AuthController;
class GroupController;
class StudentController;
class DisciplineController;
class JournalController;
class StatisticsController;
class UserController;

// Корень композиции: создаёт все слои приложения в нужном порядке,
// связывает их между собой и регистрирует контроллеры для QML.
class Application : public QObject
{
    Q_OBJECT

public:
    explicit Application(QObject *parent = nullptr);
    ~Application() override;

    bool initialize(const QString &databasePath, QString *error);

    // Регистрирует контроллеры как синглтоны модуля Attendance.Backend.
    void registerQmlSingletons();

    DatabaseManager &database();
    AuthController *authController() const;
    GroupController *groupController() const;
    StudentController *studentController() const;
    DisciplineController *disciplineController() const;
    JournalController *journalController() const;
    StatisticsController *statisticsController() const;
    UserController *userController() const;

private:
    void connectControllers();
    void refreshAll();
    void resetAll();

    std::unique_ptr<DatabaseManager> m_database;
    std::unique_ptr<SessionContext> m_session;

    std::unique_ptr<GroupRepository> m_groupRepository;
    std::unique_ptr<StudentRepository> m_studentRepository;
    std::unique_ptr<DisciplineRepository> m_disciplineRepository;
    std::unique_ptr<LessonRepository> m_lessonRepository;
    std::unique_ptr<AttendanceRepository> m_attendanceRepository;
    std::unique_ptr<UserRepository> m_userRepository;
    std::unique_ptr<AuditRepository> m_auditRepository;

    std::unique_ptr<AuthService> m_authService;
    std::unique_ptr<GroupService> m_groupService;
    std::unique_ptr<StudentService> m_studentService;
    std::unique_ptr<DisciplineService> m_disciplineService;
    std::unique_ptr<JournalService> m_journalService;
    std::unique_ptr<StatisticsService> m_statisticsService;

    AuthController *m_authController = nullptr;
    GroupController *m_groupController = nullptr;
    StudentController *m_studentController = nullptr;
    DisciplineController *m_disciplineController = nullptr;
    JournalController *m_journalController = nullptr;
    StatisticsController *m_statisticsController = nullptr;
    UserController *m_userController = nullptr;
};

} // namespace attendance
