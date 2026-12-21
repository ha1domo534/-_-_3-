import QtQuick
import QtQuick.Layouts

// Строка состояния операции: зелёная для успеха, красная для ошибки.
Rectangle {
    id: root

    property bool isError: false
    property alias text: messageText.text

    function show(message, error) {
        messageText.text = message
        isError = error
        visible = message.length > 0
        hideTimer.interval = error ? 8000 : 4000
        hideTimer.restart()
    }

    function showResult(result) {
        show(result.message, !result.ok)
    }

    function hide() {
        visible = false
    }

    visible: false
    implicitHeight: messageText.implicitHeight + 16
    radius: Theme.radius
    color: isError ? Theme.dangerSoft : Theme.successSoft
    border.color: isError ? "#e3b4b0" : "#b9d8c1"

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 3
        radius: Theme.radius
        color: root.isError ? Theme.danger : Theme.success
    }

    Text {
        id: messageText
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 14
        anchors.rightMargin: 12
        wrapMode: Text.WordWrap
        font.pixelSize: Theme.fontSize
        color: root.isError ? Theme.danger : Theme.success
        textFormat: Text.PlainText
    }

    Timer {
        id: hideTimer
        onTriggered: root.visible = false
    }
}
