import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Dialog {
    id: dialog

    function openClean() {
        currentField.text = ""
        newField.text = ""
        confirmField.text = ""
        currentField.errorText = ""
        newField.errorText = ""
        confirmField.errorText = ""
        messageBar.hide()
        open()
        currentField.focusInput()
    }

    function submit() {
        const fields = { currentPassword: currentField, newPassword: newField, confirmation: confirmField }
        for (const key in fields)
            fields[key].errorText = ""
        const result = AuthController.changePassword(currentField.text, newField.text, confirmField.text)
        if (result.ok) {
            close()
            return
        }
        if (fields[result.field] !== undefined)
            fields[result.field].errorText = result.message
        else
            messageBar.show(result.message, true)
    }

    modal: true
    anchors.centerIn: Overlay.overlay
    width: 420
    padding: 20
    title: "Смена пароля"

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radius
        border.color: Theme.borderStrong
    }

    header: Text {
        text: dialog.title
        padding: 20
        bottomPadding: 0
        font.pixelSize: Theme.fontSizeLarge
        font.weight: Font.DemiBold
        color: Theme.text
        textFormat: Text.PlainText
    }

    contentItem: ColumnLayout {
        spacing: 12

        FormField {
            id: currentField
            Layout.fillWidth: true
            label: "Текущий пароль"
            echoMode: TextInput.Password
            inputKind: "password"
            maximumLength: 64
        }
        FormField {
            id: newField
            Layout.fillWidth: true
            label: "Новый пароль"
            hint: "8–64 символа: строчная и заглавная латинская буква, цифра"
            echoMode: TextInput.Password
            inputKind: "password"
            maximumLength: 64
        }
        FormField {
            id: confirmField
            Layout.fillWidth: true
            label: "Повтор нового пароля"
            echoMode: TextInput.Password
            inputKind: "password"
            maximumLength: 64
            onAccepted: dialog.submit()
        }
        MessageBar {
            id: messageBar
            Layout.fillWidth: true
        }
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
                onClicked: dialog.close()
            }
            AppButton {
                kind: "primary"
                text: "Сохранить"
                onClicked: dialog.submit()
            }
        }
    }
}
