#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

namespace attendance {

// Выгрузка таблиц в CSV (разделитель «;», кодировка UTF-8 с BOM для Excel).
class CsvExporter
{
public:
    // Экранирует кавычки и разделители. Значения, начинающиеся с = + - @,
    // предваряются апострофом, чтобы табличный редактор не выполнил их как формулу.
    static QString escapeField(const QString &value);

    static bool write(const QString &filePath, const QStringList &header,
                      const QVector<QStringList> &rows, QString *error);

    // Имя файла строится программой: в нём нет символов, допускающих выход из каталога.
    static QString buildFileName(const QString &prefix, const QDateTime &moment);

    // ATTENDANCE_EXPORT_DIR или подкаталог exports каталога данных приложения.
    static QString exportDirectory();
};

} // namespace attendance
