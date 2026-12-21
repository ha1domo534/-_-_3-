import QtQuick
import QtQuick.Layouts

// Строка заголовков таблицы. Ячейки HeaderCell передаются как дочерние элементы.
Rectangle {
    default property alias cells: layout.data

    implicitHeight: 32
    color: Theme.surfaceAlt

    RowLayout {
        id: layout
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.border
    }
}
