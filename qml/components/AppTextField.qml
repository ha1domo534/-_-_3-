import QtQuick
import QtQuick.Controls

TextField {
    id: control

    property bool hasError: false

    implicitHeight: Theme.controlHeight
    leftPadding: 10
    rightPadding: 10
    font.pixelSize: Theme.fontSize
    color: Theme.text
    placeholderTextColor: "#8a929c"
    selectByMouse: true
    selectionColor: Theme.selection
    selectedTextColor: Theme.text

    background: Rectangle {
        radius: Theme.radius
        color: control.enabled ? Theme.surface : Theme.surfaceAlt
        border.width: control.activeFocus || control.hasError ? 2 : 1
        border.color: control.hasError ? Theme.danger
                    : control.activeFocus ? Theme.primary
                    : Theme.border
    }
}
