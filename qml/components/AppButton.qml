import QtQuick
import QtQuick.Controls

Button {
    id: control

    // primary — основное действие, secondary — обычное, danger — удаление
    property string kind: "secondary"

    implicitHeight: Theme.controlHeight
    leftPadding: 16
    rightPadding: 16
    hoverEnabled: true
    font.pixelSize: Theme.fontSize

    contentItem: Text {
        text: control.text
        font: control.font
        textFormat: Text.PlainText
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: control.kind === "primary" ? Theme.textInverse
             : control.kind === "danger" ? Theme.danger
             : Theme.text
    }

    background: Rectangle {
        radius: Theme.radius
        opacity: control.enabled ? 1.0 : 0.5
        border.width: 1
        border.color: control.kind === "primary" ? Theme.primary
                    : control.kind === "danger" ? "#d9a29e"
                    : Theme.border
        color: {
            if (control.kind === "primary")
                return control.down ? Theme.primaryPressed : control.hovered ? Theme.primaryHover : Theme.primary
            return control.down ? Theme.pressed : control.hovered ? Theme.hover : Theme.surface
        }
    }
}
