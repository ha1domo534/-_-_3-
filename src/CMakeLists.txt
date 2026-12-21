# Ядро: домен, валидация, база данных, репозитории, сервисы.
# Не зависит от QML и тестируется отдельно.
add_library(attendance_core STATIC
    core/Enums.h                        core/Enums.cpp
    core/Entities.h                     core/Entities.cpp
    core/OperationResult.h              core/OperationResult.cpp
    core/SessionContext.h               core/SessionContext.cpp

    validation/InputValidator.h         validation/InputValidator.cpp

    database/DatabaseManager.h          database/DatabaseManager.cpp
    database/SchemaMigrator.h           database/SchemaMigrator.cpp
    database/TransactionGuard.h         database/TransactionGuard.cpp
    database/DemoDataSeeder.h           database/DemoDataSeeder.cpp

    repositories/RepositoryBase.h       repositories/RepositoryBase.cpp
    repositories/GroupRepository.h      repositories/GroupRepository.cpp
    repositories/StudentRepository.h    repositories/StudentRepository.cpp
    repositories/DisciplineRepository.h repositories/DisciplineRepository.cpp
    repositories/LessonRepository.h     repositories/LessonRepository.cpp
    repositories/AttendanceRepository.h repositories/AttendanceRepository.cpp
    repositories/UserRepository.h       repositories/UserRepository.cpp
    repositories/AuditRepository.h      repositories/AuditRepository.cpp

    services/AccessPolicy.h             services/AccessPolicy.cpp
    services/ServiceBase.h
    services/PasswordHasher.h           services/PasswordHasher.cpp
    services/AuthService.h              services/AuthService.cpp
    services/GroupService.h             services/GroupService.cpp
    services/StudentService.h           services/StudentService.cpp
    services/DisciplineService.h        services/DisciplineService.cpp
    services/JournalService.h           services/JournalService.cpp
    services/StatisticsService.h        services/StatisticsService.cpp
    services/CsvExporter.h              services/CsvExporter.cpp
)

target_include_directories(attendance_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(attendance_core PUBLIC Qt6::Core Qt6::Sql Qt6::Network)
target_compile_options(attendance_core PRIVATE -Wall -Wextra)

# Слой представления: модели и контроллеры, доступные из QML.
add_library(attendance_ui STATIC
    models/VariantListModel.h           models/VariantListModel.cpp
    models/AttendanceSheetModel.h       models/AttendanceSheetModel.cpp

    controllers/AuthController.h        controllers/AuthController.cpp
    controllers/GroupController.h       controllers/GroupController.cpp
    controllers/StudentController.h     controllers/StudentController.cpp
    controllers/DisciplineController.h  controllers/DisciplineController.cpp
    controllers/JournalController.h     controllers/JournalController.cpp
    controllers/StatisticsController.h  controllers/StatisticsController.cpp
    controllers/UserController.h        controllers/UserController.cpp

    app/Application.h                   app/Application.cpp
)

target_link_libraries(attendance_ui PUBLIC attendance_core Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_options(attendance_ui PRIVATE -Wall -Wextra)

qt_add_executable(attendance
    main.cpp
    ${PROJECT_SOURCE_DIR}/qml/qml.qrc
)

target_link_libraries(attendance PRIVATE attendance_ui Qt6::QuickControls2)
target_compile_definitions(attendance PRIVATE PROJECT_VERSION_STRING="${PROJECT_VERSION}")

# На macOS собирается пакет приложения .app (для запуска без Docker).
if(APPLE)
    set_target_properties(attendance PROPERTIES
        MACOSX_BUNDLE TRUE
        OUTPUT_NAME "AttendanceTracker"
        MACOSX_BUNDLE_BUNDLE_NAME "Учёт посещаемости"
        MACOSX_BUNDLE_GUI_IDENTIFIER "ru.nstu.attendance"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
endif()

install(TARGETS attendance
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .)
