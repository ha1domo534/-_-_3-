#pragma once

#include "services/StatisticsService.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QVariantMap>

namespace attendance {

class DisciplineService;
class VariantListModel;

// Отчёт о посещаемости группы за период и выгрузка в CSV.
class StatisticsController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *model READ model CONSTANT)
    Q_PROPERTY(QAbstractItemModel *disciplineOptions READ disciplineOptions CONSTANT)
    Q_PROPERTY(bool hasReport READ hasReport NOTIFY reportChanged)
    Q_PROPERTY(int lessonsCount READ lessonsCount NOTIFY reportChanged)
    Q_PROPERTY(QString averagePercentText READ averagePercentText NOTIFY reportChanged)
    Q_PROPERTY(int belowThresholdCount READ belowThresholdCount NOTIFY reportChanged)
    Q_PROPERTY(int missedHours READ missedHours NOTIFY reportChanged)
    Q_PROPERTY(QString reportTitle READ reportTitle NOTIFY reportChanged)

public:
    StatisticsController(StatisticsService &service, DisciplineService &disciplines, QObject *parent = nullptr);

    QAbstractItemModel *model() const;
    QAbstractItemModel *disciplineOptions() const;
    bool hasReport() const;
    int lessonsCount() const;
    QString averagePercentText() const;
    int belowThresholdCount() const;
    int missedHours() const;
    QString reportTitle() const;

    Q_INVOKABLE void refreshOptions();
    Q_INVOKABLE QVariantMap build(qint64 groupId, qint64 disciplineId, const QString &from, const QString &to,
                                  const QString &threshold);
    Q_INVOKABLE QVariantMap exportCsv();
    Q_INVOKABLE QString semesterStartText() const;
    Q_INVOKABLE QString todayText() const;
    Q_INVOKABLE void reset();

signals:
    void reportChanged();

private:
    StatisticsService &m_service;
    DisciplineService &m_disciplines;
    VariantListModel *m_model;
    VariantListModel *m_disciplineOptions;
    StatisticsReport m_report;
    QString m_disciplineTitle;
    bool m_hasReport = false;
};

} // namespace attendance
