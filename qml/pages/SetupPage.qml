import QtQuick
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page
    objectName: "setupPage"

    function submit() {
        const fields = { login: loginField, fullName: nameField, password: passwordField, confirmation: confirmField }
        for (const key in fields)
            fields[key].errorText = ""
        const result = AuthController.setupAdministrator(loginField.text, nameField.text,
                                                         passwordField.text, confirmField.text)
        if (!result.ok) {
            if (fields[result.field] !== undefined)
                fields[result.field].errorText = result.message
            else
                errorBar.show(result.message, true)
        }
    }

    Component.onCompleted: loginField.focusInput()

    Panel {
        anchors.centerIn: parent
        width: 460
        height: content.implicitHeight + 64

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: 32
            spacing: 14

            ColumnLayout {
                spacing: 4
                Layout.fillWidth: true

                Text {
                    text: "Первичная настройка"
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    color: Theme.text
                    textFormat: Text.PlainText
                }
                Text {
                    Layout.fillWidth: true
                    text: "В базе нет учётных записей. Создайте администратора: он ведёт справочники и добавляет преподавателей."
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.textMuted
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
            }

            FormField {
                id: loginField
                objectName: "setupLogin"
                Layout.fillWidth: true
                label: "Логин"
                hint: "Строчные латинские буквы, цифры, «_» и «.»"
                maximumLength: 32
                inputKind: "login"
            }

            FormField {
                id: nameField
                objectName: "setupFullName"
                Layout.fillWidth: true
                label: "ФИО"
                placeholderText: "Фамилия Имя Отчество"
                maximumLength: 100
                validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё -]*$/ }
            }

            FormField {
                id: passwordField
                objectName: "setupPassword"
                Layout.fillWidth: true
                label: "Пароль"
                hint: "8–64 символа: строчная и заглавная латинская буква, цифра"
                echoMode: TextInput.Password
                inputKind: "password"
                maximumLength: 64
            }

            FormField {
                id: confirmField
                objectName: "setupConfirmation"
                Layout.fillWidth: true
                label: "Повтор пароля"
                echoMode: TextInput.Password
                inputKind: "password"
                maximumLength: 64
                onAccepted: page.submit()
            }

            MessageBar {
                id: errorBar
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "setupButton"
                Layout.fillWidth: true
                kind: "primary"
                text: "Создать и войти"
                onClicked: page.submit()
            }
        }
    }
}
