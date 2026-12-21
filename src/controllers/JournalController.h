#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace attendance {

class JournalService;
class VariantListModel;
class AttendanceSheetModel;

// Журнал: список занятий выбранной группы по дисциплине и ведомость отметок.
class JournalController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *lessonModel READ lessonModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *sheetModel READ sheetModel CONSTANT)
    Q_PROPERTY(qint64 currentLessonId READ currentLessonId NOTIFY currentLessonChanged)
    Q_PROPERTY(QString currentLessonTitle READ currentLessonTitle NOTIFY currentLessonChanged)
    Q_PROPERTY(bool hasUnsavedChanges READ hasUnsavedChanges NOTIFY unsavedChangesChanged)
    Q_PROPERTY(QVariantList lessonTypes READ lessonTypes CONSTANT)
    Q_PROPERTY(QVariantList statuses READ statuses CONSTANT)

public:
    JournalController(JournalService &service, QObject *parent = nullptr);

    QAbstractItemModel *lessonModel() const;
    QAbstractItemModel *sheetModel() const;
    qint64 currentLessonId() const;
    QString currentLessonTitle() const;
    bool hasUnsavedChanges() const;
    QVariantList lessonTypes() const;
    QVariantList statuses() const;

    Q_INVOKABLE void selectGroupAndDiscipline(qint64 groupId, qint64 disciplineId);
    Q_INVOKABLE QVariantMap createLesson(const QString &date, const QString &pair, const QString &type,
                                         const QString &topic);
    Q_INVOKABLE QVariantMap removeLesson(qint64 lessonId);
    Q_INVOKABLE void openLesson(qint64 lessonId);
    Q_INVOKABLE void closeLesson();
    Q_INVOKABLE QVariantMap saveSheet();
    Q_INVOKABLE QString todayText() const;
    Q_INVOKABLE void reset();

signals:
    void currentLessonChanged();
    void unsavedChangesChanged();
    void attendanceSaved();

private:
    void reloadLessons();

    JournalService &m_service;
    VariantListModel *m_lessonModel;
    AttendanceSheetModel *m_sheetModel;
    qint64 m_groupId = 0;
    qint64 m_disciplineId = 0;
    qint64 m_currentLessonId = 0;
    QString m_currentLessonTitle;
};

} // namespace attendance
