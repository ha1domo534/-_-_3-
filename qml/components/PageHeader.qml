import QtQuick
import QtQuick.Layouts

ColumnLayout {
    property alias title: titleItem.text
    property alias subtitle: subtitleItem.text

    spacing: 2

    Text {
        id: titleItem
        Layout.fillWidth: true
        font.pixelSize: Theme.fontSizeTitle
        font.weight: Font.DemiBold
        color: Theme.text
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    Text {
        id: subtitleItem
        Layout.fillWidth: true
        visible: text.length > 0
        font.pixelSize: Theme.fontSize
        color: Theme.textMuted
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }
}
