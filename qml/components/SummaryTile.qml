import QtQuick
import QtQuick.Layouts

Panel {
    id: root

    property alias caption: captionText.text
    property alias value: valueText.text
    property color valueColor: Theme.text

    implicitHeight: 76

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 4

        FieldLabel {
            id: captionText
            Layout.fillWidth: true
        }

        Text {
            id: valueText
            Layout.fillWidth: true
            font.pixelSize: 24
            font.weight: Font.DemiBold
            color: root.valueColor
            textFormat: Text.PlainText
            elide: Text.ElideRight
        }
    }
}
