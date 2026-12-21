#include "models/AttendanceSheetModel.h"

#include "validation/InputValidator.h"

namespace attendance {

AttendanceSheetModel::AttendanceSheetModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AttendanceSheetModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_marks.size());
}

QVariant AttendanceSheetModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_marks.size()) {
        return {};
    }
    const AttendanceMark &mark = m_marks.at(index.row());
    switch (role) {
    case StudentIdRole:   return mark.studentId;
    case NumberRole:      return index.row() + 1;
    case StudentNameRole: return mark.studentName;
    case RecordBookRole:  return mark.recordBook;
    case StatusRole:      return toDbValue(mark.status);
    case StatusTitleRole: return displayTitle(mark.status);
    case NoteRole:        return mark.note;
    default:              return {};
    }
}

QHash<int, QByteArray> AttendanceSheetModel::roleNames() const
{
    return {
        {StudentIdRole, "studentId"},
        {NumberRole, "number"},
        {StudentNameRole, "studentName"},
        {RecordBookRole, "recordBook"},
        {StatusRole, "status"},
        {StatusTitleRole, "statusTitle"},
        {NoteRole, "note"},
    };
}

void AttendanceSheetModel::setMarks(QVector<AttendanceMark> marks, bool dirty)
{
    beginResetModel();
    m_marks = std::move(marks);
    endResetModel();
    emit countChanged();
    emit summaryChanged();
    setDirty(dirty);
}

const QVector<AttendanceMark> &AttendanceSheetModel::marks() const
{
    return m_marks;
}

void AttendanceSheetModel::clear()
{
    setMarks({}, false);
}

void AttendanceSheetModel::markSaved()
{
    setDirty(false);
}

bool AttendanceSheetModel::setStatus(int row, const QString &statusValue)
{
    if (row < 0 || row >= m_marks.size()) {
        return false;
    }
    const std::optional<AttendanceStatus> status = attendanceStatusFromDb(statusValue);
    if (!status) {
        return false;
    }
    AttendanceMark &mark = m_marks[row];
    if (mark.status == *status) {
        return true;
    }
    mark.status = *status;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {StatusRole, StatusTitleRole});
    emit summaryChanged();
    setDirty(true);
    return true;
}

bool AttendanceSheetModel::setNote(int row, const QString &note)
{
    if (row < 0 || row >= m_marks.size()) {
        return false;
    }
    // Окончательная проверка выполняется при сохранении, здесь только ограничение длины.
    const QString trimmed = note.left(InputValidator::kMaxNoteLength);
    AttendanceMark &mark = m_marks[row];
    if (mark.note == trimmed) {
        return true;
    }
    mark.note = trimmed;
    const QModelIndex changed = index(row);
    emit dataChanged(changed, changed, {NoteRole});
    setDirty(true);
    return true;
}

void AttendanceSheetModel::setAllStatuses(const QString &statusValue)
{
    const std::optional<AttendanceStatus> status = attendanceStatusFromDb(statusValue);
    if (!status || m_marks.isEmpty()) {
        return;
    }
    for (AttendanceMark &mark : m_marks) {
        mark.status = *status;
    }
    emit dataChanged(index(0), index(static_cast<int>(m_marks.size()) - 1), {StatusRole, StatusTitleRole});
    emit summaryChanged();
    setDirty(true);
}

int AttendanceSheetModel::count() const
{
    return static_cast<int>(m_marks.size());
}

bool AttendanceSheetModel::isDirty() const
{
    return m_dirty;
}

int AttendanceSheetModel::presentCount() const
{
    int result = 0;
    for (const AttendanceMark &mark : m_marks) {
        if (isAttended(mark.status)) {
            ++result;
        }
    }
    return result;
}

int AttendanceSheetModel::absentCount() const
{
    return count() - presentCount();
}

void AttendanceSheetModel::setDirty(bool dirty)
{
    if (m_dirty == dirty) {
        return;
    }
    m_dirty = dirty;
    emit dirtyChanged();
}

} // namespace attendance
