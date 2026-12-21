#include "app/Application.h"
#include "database/DatabaseManager.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>

#include <cstdio>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("NSTU"));
    QGuiApplication::setApplicationName(QStringLiteral("AttendanceTracker"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Учёт посещаемости"));
    QGuiApplication::setApplicationVersion(QStringLiteral(PROJECT_VERSION_STRING));

    // Стиль Basic одинаково выглядит на всех платформах и полностью настраивается из QML.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    attendance::Application application;
    QString error;
    if (!application.initialize(attendance::DatabaseManager::defaultDatabasePath(), &error)) {
        std::fprintf(stderr, "Не удалось открыть базу данных: %s\n", qPrintable(error));
        return 1;
    }
    application.registerQmlSingletons();

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    return QGuiApplication::exec();
}
