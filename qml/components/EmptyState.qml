import QtQuick

Text {
    anchors.centerIn: parent
    width: Math.min(parent.width - 48, 420)
    horizontalAlignment: Text.AlignHCenter
    wrapMode: Text.WordWrap
    font.pixelSize: Theme.fontSize
    color: Theme.textMuted
    textFormat: Text.PlainText
}
