#include "database/DatabaseManager.h"

#include "database/SchemaMigrator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

Q_LOGGING_CATEGORY(lcDatabase, "attendance.database")

namespace attendance {

namespace {
const QString kMemoryPath = QStringLiteral(":memory:");
}

DatabaseManager::DatabaseManager(QString connectionName)
    : m_connectionName(std::move(connectionName))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &path)
{
    close();

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        m_lastError = QStringLiteral("Драйвер SQLite недоступен");
        return false;
    }

    const bool inMemory = path == kMemoryPath;
    if (!inMemory) {
        const QFileInfo info(path);
        if (!QDir().mkpath(info.absolutePath())) {
            m_lastError = QStringLiteral("Не удалось создать каталог базы данных");
            return false;
        }
    }

    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
        db.setDatabaseName(path);
        if (!db.open()) {
            m_lastError = db.lastError().text();
            qCWarning(lcDatabase) << "open failed:" << m_lastError;
            return false;
        }
    }

    if (!inMemory) {
        restrictFilePermissions(path);
    }

    if (!configureConnection()) {
        return false;
    }

    QString migrationError;
    QSqlDatabase db = database();
    if (!SchemaMigrator::migrate(db, &migrationError)) {
        m_lastError = migrationError;
        qCWarning(lcDatabase) << "migration failed:" << migrationError;
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (!QSqlDatabase::contains(m_connectionName)) {
        return;
    }
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName) && database().isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

QString DatabaseManager::defaultDatabasePath()
{
    const QByteArray fromEnvironment = qgetenv("ATTENDANCE_DB_PATH");
    if (!fromEnvironment.isEmpty()) {
        return QString::fromLocal8Bit(fromEnvironment);
    }
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dataDir).filePath(QStringLiteral("attendance.db"));
}

bool DatabaseManager::configureConnection()
{
    // Внешние ключи в SQLite по умолчанию выключены, включаем явно.
    // secure_delete затирает удалённые данные нулями.
    const QStringList pragmas = {
        QStringLiteral("PRAGMA foreign_keys = ON"),
        QStringLiteral("PRAGMA secure_delete = ON"),
        QStringLiteral("PRAGMA busy_timeout = 5000"),
        QStringLiteral("PRAGMA journal_mode = WAL"),
        QStringLiteral("PRAGMA synchronous = NORMAL"),
    };

    QSqlDatabase db = database();
    for (const QString &pragma : pragmas) {
        QSqlQuery query(db);
        if (!query.exec(pragma)) {
            m_lastError = query.lastError().text();
            qCWarning(lcDatabase) << pragma << "failed:" << m_lastError;
            return false;
        }
    }
    return true;
}

void DatabaseManager::restrictFilePermissions(const QString &path)
{
    // База содержит персональные данные студентов: доступ только владельцу.
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

} // namespace attendance
