import QtQuick
import QtQuick.Layouts

// Строка таблицы с подсветкой при наведении и выделении.
Rectangle {
    id: root

    default property alias cells: layout.data
    property bool selected: false
    property bool highlighted: false   // например, посещаемость ниже порога
    property int rowIndex: 0

    signal clicked()

    implicitHeight: Theme.rowHeight
    color: selected ? Theme.selection
         : mouseArea.containsMouse ? Theme.hover
         : highlighted ? Theme.dangerSoft
         : rowIndex % 2 === 1 ? Theme.surfaceAlt
         : Theme.surface

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        onClicked: root.clicked()
    }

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
        color: "#e8eaed"
    }

    Rectangle {
        visible: root.selected
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 3
        color: Theme.primary
    }
}
