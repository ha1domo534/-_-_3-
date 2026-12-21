import QtQuick
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page
    objectName: "loginPage"

    function submit() {
        const result = AuthController.login(loginField.text, passwordField.text)
        if (!result.ok) {
            passwordField.text = ""
            errorBar.show(result.message, true)
            passwordField.focusInput()
        }
    }

    Component.onCompleted: loginField.focusInput()

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    Panel {
        anchors.centerIn: parent
        width: 420
        height: content.implicitHeight + 64

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 32
            spacing: 16

            ColumnLayout {
                spacing: 4
                Layout.fillWidth: true

                Text {
                    text: "Учёт посещаемости студентов"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: Theme.text
                    textFormat: Text.PlainText
                }
                Text {
                    text: "НГТУ, факультет автоматики и вычислительной техники"
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.textMuted
                    textFormat: Text.PlainText
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: Theme.border
            }

            FormField {
                id: loginField
                objectName: "loginField"
                Layout.fillWidth: true
                label: "Логин"
                maximumLength: 32
                inputKind: "login"
                onAccepted: passwordField.focusInput()
            }

            FormField {
                id: passwordField
                objectName: "passwordField"
                Layout.fillWidth: true
                label: "Пароль"
                echoMode: TextInput.Password
                inputKind: "password"
                maximumLength: 64
                onAccepted: page.submit()
            }

            MessageBar {
                id: errorBar
                objectName: "loginMessage"
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "loginButton"
                Layout.fillWidth: true
                kind: "primary"
                text: "Войти"
                onClicked: page.submit()
            }

            Text {
                Layout.fillWidth: true
                text: "После пяти неудачных попыток вход блокируется на 5 минут."
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.textMuted
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
            }
        }
    }
}
