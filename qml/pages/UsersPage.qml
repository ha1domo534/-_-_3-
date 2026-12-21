import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    property var selectedId: 0
    property bool selectedIsCurrent: false

    function activate() {
        UserController.refresh()
    }

    function clearForm() {
        loginField.text = ""
        nameField.text = ""
        passwordField.text = ""
        confirmField.text = ""
        roleCombo.currentIndex = 0
        for (const field of [loginField, nameField, passwordField, confirmField])
            field.errorText = ""
    }

    function create() {
        const fields = { login: loginField, fullName: nameField, password: passwordField, confirmation: confirmField }
        for (const key in fields)
            fields[key].errorText = ""
        const result = UserController.createUser(loginField.text, nameField.text, passwordField.text,
                                                 confirmField.text, roleCombo.currentValue)
        if (result.ok) {
            messageBar.showResult(result)
            clearForm()
        } else if (fields[result.field] !== undefined) {
            fields[result.field].errorText = result.message
            if (result.field === "password" || result.field === "confirmation") {
                passwordField.text = ""
                confirmField.text = ""
            }
        } else {
            messageBar.showResult(result)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding
        spacing: 16

        PageHeader {
            Layout.fillWidth: true
            title: "Пользователи"
            subtitle: "Учётные записи администраторов и преподавателей"
        }

        MessageBar {
            id: messageBar
            objectName: "usersMessage"
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    TableHeader {
                        Layout.fillWidth: true
                        HeaderCell { text: "Логин"; columnWidth: 140 }
                        HeaderCell { text: "ФИО" }
                        HeaderCell { text: "Роль"; columnWidth: 130 }
                        HeaderCell { text: "Состояние"; columnWidth: 150 }
                    }

                    ListView {
                        id: userList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: UserController.model
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            rowIndex: index
                            selected: model.id === page.selectedId
                            onClicked: {
                                page.selectedId = model.id
                                page.selectedIsCurrent = model.isCurrent
                            }

                            Cell { text: model.login; columnWidth: 140; font.weight: Font.DemiBold }
                            Cell { text: model.fullName + (model.isCurrent ? " (вы)" : "") }
                            Cell { text: model.roleTitle; columnWidth: 130 }
                            Cell { text: model.stateText; columnWidth: 150; color: Theme.textMuted }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 10
                        Text {
                            Layout.fillWidth: true
                            text: "Записей: " + userList.count
                            font.pixelSize: Theme.fontSizeSmall
                            color: Theme.textMuted
                            textFormat: Text.PlainText
                        }
                        AppButton {
                            kind: "danger"
                            text: "Удалить выбранного"
                            enabled: page.selectedId > 0 && !page.selectedIsCurrent
                            onClicked: deleteDialog.ask("Удаление пользователя",
                                                        "Учётная запись будет удалена. Записи журнала действий сохранятся.")
                        }
                    }
                }
            }

            Panel {
                Layout.preferredWidth: 340
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    SectionTitle { text: "Новый пользователь" }

                    FormField {
                        id: loginField
                        objectName: "userLoginField"
                        Layout.fillWidth: true
                        label: "Логин"
                        maximumLength: 32
                        inputKind: "login"
                    }

                    FormField {
                        id: nameField
                        objectName: "userNameField"
                        Layout.fillWidth: true
                        label: "ФИО"
                        placeholderText: "Фамилия Имя Отчество"
                        maximumLength: 100
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё -]*$/ }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        FieldLabel { text: "Роль" }
                        AppComboBox {
                            id: roleCombo
                            Layout.fillWidth: true
                            model: UserController.roles
                            textRole: "title"
                            valueRole: "value"
                        }
                    }

                    FormField {
                        id: passwordField
                        objectName: "userPasswordField"
                        Layout.fillWidth: true
                        label: "Пароль"
                        hint: "8–64 символа: строчная и заглавная латинская буква, цифра"
                        echoMode: TextInput.Password
                        inputKind: "password"
                        maximumLength: 64
                    }

                    FormField {
                        id: confirmField
                        objectName: "userConfirmField"
                        Layout.fillWidth: true
                        label: "Повтор пароля"
                        echoMode: TextInput.Password
                        inputKind: "password"
                        maximumLength: 64
                        onAccepted: page.create()
                    }

                    Item { Layout.fillHeight: true }

                    AppButton {
                        objectName: "userCreateButton"
                        Layout.fillWidth: true
                        kind: "primary"
                        text: "Создать учётную запись"
                        onClicked: page.create()
                    }
                }
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog
        onConfirmed: {
            const result = UserController.removeUser(page.selectedId)
            messageBar.showResult(result)
            if (result.ok)
                page.selectedId = 0
        }
    }
}
