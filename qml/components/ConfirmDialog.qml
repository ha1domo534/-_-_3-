import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root

    property string message: ""
    property string confirmText: "Удалить"
    property bool destructive: true

    signal confirmed()

    function ask(dialogTitle, dialogMessage) {
        title = dialogTitle
        message = dialogMessage
        open()
    }

    modal: true
    anchors.centerIn: Overlay.overlay
    width: 420
    padding: 20

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.borderStrong
    }

    header: Text {
        text: root.title
        padding: 20
        bottomPadding: 0
        font.pixelSize: Theme.fontSizeLarge
        font.weight: Font.DemiBold
        color: Theme.text
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    contentItem: Text {
        text: root.message
        wrapMode: Text.WordWrap
        font.pixelSize: Theme.fontSize
        color: Theme.text
        textFormat: Text.PlainText
    }

    footer: Item {
        implicitHeight: Theme.controlHeight + 20

        RowLayout {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.rightMargin: 20
            spacing: 8

            AppButton {
                text: "Отмена"
                onClicked: root.close()
            }

            AppButton {
                objectName: "confirmDialogAccept"
                text: root.confirmText
                kind: root.destructive ? "danger" : "primary"
                onClicked: {
                    root.close()
                    root.confirmed()
                }
            }
        }
    }
}
