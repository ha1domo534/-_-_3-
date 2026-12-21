#include "services/CsvExporter.h"

#include <QDir>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace attendance {

namespace {
const QChar kSeparator = QLatin1Char(';');
}

QString CsvExporter::escapeField(const QString &value)
{
    QString field = value;
    if (!field.isEmpty()) {
        const QChar first = field.at(0);
        if (first == QLatin1Char('=') || first == QLatin1Char('+') || first == QLatin1Char('-')
            || first == QLatin1Char('@') || first == QLatin1Char('\t') || first == QLatin1Char('\r')) {
            field.prepend(QLatin1Char('\''));
        }
    }
    const bool needsQuotes = field.contains(kSeparator) || field.contains(QLatin1Char('"'))
                             || field.contains(QLatin1Char('\n')) || field.contains(QLatin1Char('\r'));
    if (needsQuotes) {
        field.replace(QLatin1String("\""), QLatin1String("\"\""));
        field = QLatin1Char('"') + field + QLatin1Char('"');
    }
    return field;
}

bool CsvExporter::write(const QString &filePath, const QStringList &header,
                        const QVector<QStringList> &rows, QString *error)
{
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error != nullptr) {
            *error = file.errorString();
        }
        return false;
    }

    auto writeLine = [&file](const QStringList &cells) {
        QStringList escaped;
        escaped.reserve(cells.size());
        for (const QString &cell : cells) {
            escaped.push_back(escapeField(cell));
        }
        file.write(escaped.join(kSeparator).toUtf8());
        file.write("\r\n");
    };

    file.write("\xEF\xBB\xBF");
    writeLine(header);
    for (const QStringList &row : rows) {
        writeLine(row);
    }

    if (!file.commit()) {
        if (error != nullptr) {
            *error = file.errorString();
        }
        return false;
    }
    return true;
}

QString CsvExporter::buildFileName(const QString &prefix, const QDateTime &moment)
{
    static const QRegularExpression unsafe(QStringLiteral("[^A-Za-z0-9А-Яа-яЁё_-]"));
    QString safePrefix = prefix;
    safePrefix.replace(unsafe, QStringLiteral("_"));
    safePrefix = safePrefix.left(40);
    return QStringLiteral("attendance_%1_%2.csv")
        .arg(safePrefix, moment.toString(QStringLiteral("yyyyMMdd_HHmmss")));
}

QString CsvExporter::exportDirectory()
{
    const QByteArray fromEnvironment = qgetenv("ATTENDANCE_EXPORT_DIR");
    if (!fromEnvironment.isEmpty()) {
        return QString::fromLocal8Bit(fromEnvironment);
    }
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
        .filePath(QStringLiteral("exports"));
}

} // namespace attendance
