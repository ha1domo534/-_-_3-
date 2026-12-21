# Вспомогательная утилита: проходит по экранам приложения на демонстрационных
# данных и сохраняет снимки окон для пояснительной записки. В поставку не входит.
qt_add_executable(attendance_screenshots
    main.cpp
    ${PROJECT_SOURCE_DIR}/qml/qml.qrc
)

target_link_libraries(attendance_screenshots PRIVATE attendance_ui Qt6::QuickControls2)
