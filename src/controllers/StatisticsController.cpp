#include "controllers/StatisticsController.h"

#include "models/VariantListModel.h"
#include "services/CsvExporter.h"
#include "services/DisciplineService.h"

#include <QDir>
#include <QLocale>

namespace attendance {

namespace {

QString formatPercent(double value)
{
    return QLocale(QLocale::Russian, QLocale::Russia).toString(value, 'f', 1);
}

} // namespace

StatisticsController::StatisticsController(StatisticsService &service, DisciplineService &disciplines,
                                           QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_disciplines(disciplines)
    , m_model(new VariantListModel({QStringLiteral("number"), QStringLiteral("studentName"),
                                    QStringLiteral("recordBook"), QStringLiteral("total"),
                                    QStringLiteral("present"), QStringLiteral("late"),
                                    QStringLiteral("absent"), QStringLiteral("excused"),
                                    QStringLiteral("percent"), QStringLiteral("percentText"),
                                    QStringLiteral("belowThreshold")},
                                   this))
    , m_disciplineOptions(new VariantListModel({QStringLiteral("id"), QStringLiteral("name")}, this))
{
}

QAbstractItemModel *StatisticsController::model() const
{
    return m_model;
}

QAbstractItemModel *StatisticsController::disciplineOptions() const
{
    return m_disciplineOptions;
}

bool StatisticsController::hasReport() const
{
    return m_hasReport;
}

int StatisticsController::lessonsCount() const
{
    return m_report.lessonsCount;
}

QString StatisticsController::averagePercentText() const
{
    return m_hasReport ? formatPercent(m_report.averagePercent) + QStringLiteral(" %") : QString();
}

int StatisticsController::belowThresholdCount() const
{
    return m_report.belowThresholdCount;
}

int StatisticsController::missedHours() const
{
    return m_report.missedHours;
}

QString StatisticsController::reportTitle() const
{
    if (!m_hasReport) {
        return {};
    }
    return QStringLiteral("Группа %1, %2, %3 – %4")
        .arg(m_report.groupCode, m_disciplineTitle,
             m_report.from.toString(QStringLiteral("dd.MM.yyyy")),
             m_report.to.toString(QStringLiteral("dd.MM.yyyy")));
}

void StatisticsController::refreshOptions()
{
    QVector<QVariantMap> rows;
    rows.push_back({{QStringLiteral("id"), 0}, {QStringLiteral("name"), QStringLiteral("Все дисциплины")}});
    for (const Discipline &discipline : m_disciplines.list()) {
        rows.push_back({{QStringLiteral("id"), discipline.id}, {QStringLiteral("name"), discipline.name}});
    }
    m_disciplineOptions->setRows(std::move(rows));
}

QVariantMap StatisticsController::build(qint64 groupId, qint64 disciplineId, const QString &from,
                                        const QString &to, const QString &threshold)
{
    StatisticsReport report;
    const OperationResult result =
        m_service.build(StatisticsRequest{groupId, disciplineId, from, to, threshold}, &report);
    if (!result.ok) {
        return result.toVariantMap();
    }

    m_report = report;
    m_hasReport = true;
    const int optionIndex = m_disciplineOptions->indexOfId(disciplineId);
    m_disciplineTitle = optionIndex >= 0
                            ? m_disciplineOptions->get(optionIndex).value(QStringLiteral("name")).toString()
                            : QString();

    QVector<QVariantMap> rows;
    int number = 1;
    for (const StudentStatistics &row : m_report.rows) {
        rows.push_back({
            {QStringLiteral("number"), number++},
            {QStringLiteral("studentName"), row.studentName},
            {QStringLiteral("recordBook"), row.recordBook},
            {QStringLiteral("total"), row.totalMarks},
            {QStringLiteral("present"), row.present},
            {QStringLiteral("late"), row.late},
            {QStringLiteral("absent"), row.absent},
            {QStringLiteral("excused"), row.excused},
            {QStringLiteral("percent"), row.attendancePercent},
            {QStringLiteral("percentText"), row.totalMarks > 0 ? formatPercent(row.attendancePercent) : QStringLiteral("—")},
            {QStringLiteral("belowThreshold"), row.belowThreshold},
        });
    }
    m_model->setRows(std::move(rows));
    emit reportChanged();
    return result.toVariantMap();
}

QVariantMap StatisticsController::exportCsv()
{
    if (!m_hasReport) {
        return OperationResult::failure(QStringLiteral("Сначала сформируйте отчёт")).toVariantMap();
    }

    const QString directory = CsvExporter::exportDirectory();
    if (!QDir().mkpath(directory)) {
        return OperationResult::failure(QStringLiteral("Не удалось создать каталог выгрузки")).toVariantMap();
    }
    const QString path = QDir(directory).filePath(
        CsvExporter::buildFileName(m_report.groupCode, QDateTime::currentDateTime()));

    const QStringList header = {
        QStringLiteral("№"), QStringLiteral("ФИО"), QStringLiteral("Зачётная книжка"),
        QStringLiteral("Отметок"), QStringLiteral("Присутствовал"), QStringLiteral("Опоздал"),
        QStringLiteral("Отсутствовал"), QStringLiteral("Уважительная причина"),
        QStringLiteral("Посещаемость, %"), QStringLiteral("Ниже порога")};

    QVector<QStringList> rows;
    int number = 1;
    for (const StudentStatistics &row : m_report.rows) {
        rows.push_back({QString::number(number++), row.studentName, row.recordBook,
                        QString::number(row.totalMarks), QString::number(row.present),
                        QString::number(row.late), QString::number(row.absent), QString::number(row.excused),
                        formatPercent(row.attendancePercent),
                        row.belowThreshold ? QStringLiteral("да") : QStringLiteral("нет")});
    }

    QString error;
    if (!CsvExporter::write(path, header, rows, &error)) {
        return OperationResult::failure(QStringLiteral("Не удалось записать файл")).toVariantMap();
    }
    return OperationResult::success(QStringLiteral("Файл сохранён: %1").arg(QDir::toNativeSeparators(path)))
        .toVariantMap();
}

QString StatisticsController::semesterStartText() const
{
    const QDate today = QDate::currentDate();
    const QDate start = today.month() >= 9 ? QDate(today.year(), 9, 1)
                        : today.month() >= 2 ? QDate(today.year(), 2, 9)
                                             : QDate(today.year() - 1, 9, 1);
    return start.toString(QStringLiteral("dd.MM.yyyy"));
}

QString StatisticsController::todayText() const
{
    return QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy"));
}

void StatisticsController::reset()
{
    m_hasReport = false;
    m_report = StatisticsReport();
    m_model->setRows({});
    emit reportChanged();
}

} // namespace attendance
