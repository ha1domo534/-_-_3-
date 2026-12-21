import QtQuick
import QtQuick.Layouts

// Ячейка таблицы. Данные выводятся только как обычный текст:
// HTML-разметка из базы не интерпретируется.
Text {
    property int columnWidth: 0

    Layout.preferredWidth: columnWidth > 0 ? columnWidth : -1
    Layout.fillWidth: columnWidth === 0
    font.pixelSize: Theme.fontSize
    color: Theme.text
    textFormat: Text.PlainText
    elide: Text.ElideRight
    verticalAlignment: Text.AlignVCenter
}
