import QtQuick
import QtQuick.Layouts

Text {
    property int columnWidth: 0   // 0 — колонка занимает оставшееся место

    Layout.preferredWidth: columnWidth > 0 ? columnWidth : -1
    Layout.fillWidth: columnWidth === 0
    font.pixelSize: Theme.fontSizeSmall
    font.weight: Font.DemiBold
    color: Theme.textMuted
    textFormat: Text.PlainText
    elide: Text.ElideRight
}
