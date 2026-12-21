import QtQuick
import QtQuick.Layouts

// Переключатель отметки студента: четыре взаимоисключающих варианта.
RowLayout {
    id: root

    property string status: "present"

    signal statusSelected(string value)

    readonly property var options: [
        { value: "present", title: "Был" },
        { value: "late", title: "Опоздал" },
        { value: "absent", title: "Не был" },
        { value: "excused", title: "Уваж." }
    ]

    spacing: 0

    Repeater {
        model: root.options

        Rectangle {
            id: segment

            required property var modelData
            required property int index
            readonly property bool checked: root.status === modelData.value

            Layout.preferredWidth: 66
            Layout.preferredHeight: 26
            color: checked ? Theme.statusSoftColor(modelData.value)
                 : segmentArea.containsMouse ? Theme.hover : Theme.surface
            border.width: 1
            border.color: checked ? Theme.statusColor(modelData.value) : Theme.border

            Text {
                anchors.centerIn: parent
                text: segment.modelData.title
                font.pixelSize: Theme.fontSizeSmall
                font.weight: segment.checked ? Font.DemiBold : Font.Normal
                color: segment.checked ? Theme.statusColor(segment.modelData.value) : Theme.textMuted
                textFormat: Text.PlainText
            }

            MouseArea {
                id: segmentArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.statusSelected(segment.modelData.value)
            }
        }
    }
}
