#include "controllers/JournalController.h"

#include "models/AttendanceSheetModel.h"
#include "models/VariantListModel.h"
#include "services/JournalService.h"

#include <QLocale>

namespace attendance {

namespace {

QString lessonTitle(const Lesson &lesson)
{
    const QLocale russian(QLocale::Russian, QLocale::Russia);
    return QStringLiteral("%1, %2, %3 пара (%4), %5")
        .arg(lesson.date.toString(QStringLiteral("dd.MM.yyyy")),
             russian.dayName(lesson.date.dayOfWeek(), QLocale::ShortFormat))
        .arg(lesson.pairNumber)
        .arg(pairTimeRange(lesson.pairNumber), displayTitle(lesson.type).toLower());
}

} // namespace

JournalController::JournalController(JournalService &service, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_lessonModel(new VariantListModel({QStringLiteral("id"), QStringLiteral("dateText"),
                                          QStringLiteral("weekday"), QStringLiteral("pairNumber"),
                                          QStringLiteral("pairTime"), QStringLiteral("typeTitle"),
                                          QStringLiteral("topic")},
                                         this))
    , m_sheetModel(new AttendanceSheetModel(this))
{
    connect(m_sheetModel, &AttendanceSheetModel::dirtyChanged, this, &JournalController::unsavedChangesChanged);
}

QAbstractItemModel *JournalController::lessonModel() const
{
    return m_lessonModel;
}

QAbstractItemModel *JournalController::sheetModel() const
{
    return m_sheetModel;
}

qint64 JournalController::currentLessonId() const
{
    return m_currentLessonId;
}

QString JournalController::currentLessonTitle() const
{
    return m_currentLessonTitle;
}

bool JournalController::hasUnsavedChanges() const
{
    return m_sheetModel->isDirty();
}

QVariantList JournalController::lessonTypes() const
{
    QVariantList result;
    for (auto type : {LessonType::Lecture, LessonType::Practice, LessonType::Laboratory}) {
        result.push_back(QVariantMap{{QStringLiteral("value"), toDbValue(type)},
                                     {QStringLiteral("title"), displayTitle(type)}});
    }
    return result;
}

QVariantList JournalController::statuses() const
{
    QVariantList result;
    for (auto status : {AttendanceStatus::Present, AttendanceStatus::Late, AttendanceStatus::Absent,
                        AttendanceStatus::Excused}) {
        result.push_back(QVariantMap{{QStringLiteral("value"), toDbValue(status)},
                                     {QStringLiteral("title"), displayTitle(status)}});
    }
    return result;
}

void JournalController::selectGroupAndDiscipline(qint64 groupId, qint64 disciplineId)
{
    m_groupId = groupId;
    m_disciplineId = disciplineId;
    closeLesson();
    reloadLessons();
}

QVariantMap JournalController::createLesson(const QString &date, const QString &pair, const QString &type,
                                            const QString &topic)
{
    const OperationResult result =
        m_service.createLesson(m_groupId, m_disciplineId, LessonInput{date, pair, type, topic});
    if (result.ok) {
        reloadLessons();
        openLesson(result.id);
    }
    return result.toVariantMap();
}

QVariantMap JournalController::removeLesson(qint64 lessonId)
{
    const OperationResult result = m_service.removeLesson(lessonId);
    if (result.ok) {
        if (lessonId == m_currentLessonId) {
            closeLesson();
        }
        reloadLessons();
        emit attendanceSaved();
    }
    return result.toVariantMap();
}

void JournalController::openLesson(qint64 lessonId)
{
    const std::optional<Lesson> lesson = m_service.lesson(lessonId);
    if (!lesson) {
        closeLesson();
        return;
    }
    bool hasSavedMarks = false;
    QVector<AttendanceMark> marks = m_service.loadSheet(lessonId, &hasSavedMarks);
    m_currentLessonId = lessonId;
    m_currentLessonTitle = lessonTitle(*lesson);
    // Новая ведомость заполняется отметкой «присутствовал» и считается несохранённой.
    m_sheetModel->setMarks(std::move(marks), !hasSavedMarks);
    emit currentLessonChanged();
}

void JournalController::closeLesson()
{
    m_currentLessonId = 0;
    m_currentLessonTitle.clear();
    m_sheetModel->clear();
    emit currentLessonChanged();
}

QVariantMap JournalController::saveSheet()
{
    if (m_currentLessonId == 0) {
        return OperationResult::failure(QStringLiteral("Выберите занятие")).toVariantMap();
    }
    const OperationResult result = m_service.saveSheet(m_currentLessonId, m_sheetModel->marks());
    if (result.ok) {
        m_sheetModel->markSaved();
        emit attendanceSaved();
    }
    return result.toVariantMap();
}

QString JournalController::todayText() const
{
    return QDate::currentDate().toString(QStringLiteral("dd.MM.yyyy"));
}

void JournalController::reset()
{
    m_groupId = 0;
    m_disciplineId = 0;
    closeLesson();
    m_lessonModel->setRows({});
}

void JournalController::reloadLessons()
{
    const QLocale russian(QLocale::Russian, QLocale::Russia);
    QVector<QVariantMap> rows;
    for (const Lesson &lesson : m_service.lessons(m_groupId, m_disciplineId)) {
        rows.push_back({
            {QStringLiteral("id"), lesson.id},
            {QStringLiteral("dateText"), lesson.date.toString(QStringLiteral("dd.MM.yyyy"))},
            {QStringLiteral("weekday"), russian.dayName(lesson.date.dayOfWeek(), QLocale::ShortFormat)},
            {QStringLiteral("pairNumber"), lesson.pairNumber},
            {QStringLiteral("pairTime"), pairTimeRange(lesson.pairNumber)},
            {QStringLiteral("typeTitle"), displayTitle(lesson.type)},
            {QStringLiteral("topic"), lesson.topic},
        });
    }
    m_lessonModel->setRows(std::move(rows));
}

} // namespace attendance
