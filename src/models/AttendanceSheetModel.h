#pragma once

#include "core/Entities.h"

#include <QAbstractListModel>
#include <QVector>

namespace attendance {

// Редактируемая ведомость занятия: строка — студент и его отметка.
class AttendanceSheetModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool dirty READ isDirty NOTIFY dirtyChanged)
    Q_PROPERTY(int presentCount READ presentCount NOTIFY summaryChanged)
    Q_PROPERTY(int absentCount READ absentCount NOTIFY summaryChanged)

public:
    enum Role {
        StudentIdRole = Qt::UserRole + 1,
        NumberRole,
        StudentNameRole,
        RecordBookRole,
        StatusRole,
        StatusTitleRole,
        NoteRole
    };
    Q_ENUM(Role)

    explicit AttendanceSheetModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setMarks(QVector<AttendanceMark> marks, bool dirty);
    const QVector<AttendanceMark> &marks() const;
    void clear();
    void markSaved();

    Q_INVOKABLE bool setStatus(int row, const QString &statusValue);
    Q_INVOKABLE bool setNote(int row, const QString &note);
    Q_INVOKABLE void setAllStatuses(const QString &statusValue);

    int count() const;
    bool isDirty() const;
    int presentCount() const;
    int absentCount() const;

signals:
    void countChanged();
    void dirtyChanged();
    void summaryChanged();

private:
    void setDirty(bool dirty);

    QVector<AttendanceMark> m_marks;
    bool m_dirty = false;
};

} // namespace attendance
