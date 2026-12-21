import QtQuick
import QtQuick.Controls

ComboBox {
    id: control

    property bool hasError: false

    implicitHeight: Theme.controlHeight
    font.pixelSize: Theme.fontSize

    contentItem: Text {
        leftPadding: 10
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.text : Theme.textMuted
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Theme.radius
        color: control.enabled ? (control.hovered ? Theme.surfaceAlt : Theme.surface) : Theme.surfaceAlt
        border.width: control.activeFocus || control.hasError ? 2 : 1
        border.color: control.hasError ? Theme.danger
                    : control.activeFocus ? Theme.primary
                    : Theme.border
    }
}
