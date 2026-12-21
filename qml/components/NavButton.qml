import QtQuick

Rectangle {
    id: root

    property alias text: label.text
    property bool active: false

    signal clicked()

    implicitHeight: 38
    color: active ? Theme.sidebarActive : mouseArea.containsMouse ? "#1f2a37" : "transparent"

    Rectangle {
        visible: root.active
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 3
        color: Theme.sidebarAccent
    }

    Text {
        id: label
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 20
        anchors.rightMargin: 12
        font.pixelSize: Theme.fontSize
        font.weight: root.active ? Font.DemiBold : Font.Normal
        color: root.active ? "#ffffff" : Theme.sidebarText
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
