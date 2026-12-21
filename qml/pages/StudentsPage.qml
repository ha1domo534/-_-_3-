import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    property var editedId: 0
    property var groupOptions: []

    function activate() {
        rebuildGroupOptions()
        StudentController.refresh()
    }

    function rebuildGroupOptions() {
        const model = GroupController.model
        const options = []
        for (let i = 0; i < model.count; ++i) {
            const row = model.get(i)
            options.push({ id: row.id, code: row.code })
        }
        groupOptions = options
        filterCombo.model = [{ id: 0, code: "Все группы" }].concat(options)
        formGroupCombo.model = options
    }

    function clearForm() {
        editedId = 0
        lastNameField.text = ""
        firstNameField.text = ""
        middleNameField.text = ""
        recordBookField.text = ""
        const filterGroup = StudentController.groupFilter
        formGroupCombo.currentIndex = Math.max(0, indexOfGroup(filterGroup))
        clearErrors()
    }

    function clearErrors() {
        for (const field of [lastNameField, firstNameField, middleNameField, recordBookField])
            field.errorText = ""
        formGroupCombo.hasError = false
    }

    function indexOfGroup(groupId) {
        for (let i = 0; i < groupOptions.length; ++i) {
            if (groupOptions[i].id === groupId)
                return i
        }
        return -1
    }

    function editStudent(row) {
        clearErrors()
        editedId = row.id
        lastNameField.text = row.lastName
        firstNameField.text = row.firstName
        middleNameField.text = row.middleName
        recordBookField.text = row.recordBook
        formGroupCombo.currentIndex = indexOfGroup(row.groupId)
    }

    function save() {
        clearErrors()
        const groupId = formGroupCombo.currentIndex >= 0 ? groupOptions[formGroupCombo.currentIndex].id : 0
        const result = StudentController.save(editedId, groupId, lastNameField.text, firstNameField.text,
                                              middleNameField.text, recordBookField.text)
        const fields = { lastName: lastNameField, firstName: firstNameField,
                         middleName: middleNameField, recordBook: recordBookField }
        if (result.ok) {
            messageBar.showResult(result)
            clearForm()
        } else if (fields[result.field] !== undefined) {
            fields[result.field].errorText = result.message
        } else {
            formGroupCombo.hasError = result.field === "group"
            messageBar.showResult(result)
        }
    }

    Connections {
        target: GroupController
        function onGroupsChanged() { page.rebuildGroupOptions() }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            PageHeader {
                Layout.fillWidth: true
                title: "Студенты"
                subtitle: "Контингент групп и номера зачётных книжек"
            }

            ColumnLayout {
                spacing: 4
                FieldLabel { text: "Группа" }
                AppComboBox {
                    id: filterCombo
                    objectName: "studentFilterCombo"
                    Layout.preferredWidth: 170
                    textRole: "code"
                    valueRole: "id"
                    onActivated: StudentController.groupFilter = currentValue
                }
            }

            ColumnLayout {
                spacing: 4
                FieldLabel { text: "Поиск" }
                AppTextField {
                    id: searchField
                    objectName: "studentSearchField"
                    Layout.preferredWidth: 260
                    placeholderText: "ФИО или номер зачётной книжки"
                    maximumLength: 50
                    onTextEdited: searchTimer.restart()
                }
                Timer {
                    id: searchTimer
                    interval: 250
                    onTriggered: StudentController.searchText = searchField.text
                }
            }
        }

        MessageBar {
            id: messageBar
            objectName: "studentsMessage"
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
                        HeaderCell { text: "№"; columnWidth: 32 }
                        HeaderCell { text: "ФИО" }
                        HeaderCell { text: "Группа"; columnWidth: 100 }
                        HeaderCell { text: "Зачётная книжка"; columnWidth: 130 }
                    }

                    ListView {
                        id: studentList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: StudentController.model
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            rowIndex: index
                            selected: model.id === page.editedId
                            onClicked: page.editStudent(StudentController.model.get(index))

                            Cell { text: model.number; columnWidth: 32; color: Theme.textMuted }
                            Cell { text: model.fullName }
                            Cell { text: model.groupCode; columnWidth: 100 }
                            Cell { text: model.recordBook; columnWidth: 130 }
                        }

                        EmptyState {
                            visible: studentList.count === 0
                            text: searchField.text.length > 0 ? "Ничего не найдено" : "Студентов пока нет"
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                    Text {
                        Layout.margins: 10
                        Layout.leftMargin: 12
                        text: "Записей: " + studentList.count
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.textMuted
                        textFormat: Text.PlainText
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

                    SectionTitle {
                        text: page.editedId > 0 ? "Редактирование" : "Новый студент"
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: !AuthController.isAdmin
                        text: "Изменение списка студентов доступно администратору."
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        FieldLabel { text: "Группа" }
                        AppComboBox {
                            id: formGroupCombo
                            Layout.fillWidth: true
                            enabled: AuthController.isAdmin
                            textRole: "code"
                            onActivated: hasError = false
                        }
                    }

                    FormField {
                        id: lastNameField
                        objectName: "studentLastName"
                        Layout.fillWidth: true
                        label: "Фамилия"
                        enabled: AuthController.isAdmin
                        maximumLength: 50
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё-]*$/ }
                    }

                    FormField {
                        id: firstNameField
                        objectName: "studentFirstName"
                        Layout.fillWidth: true
                        label: "Имя"
                        enabled: AuthController.isAdmin
                        maximumLength: 50
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё-]*$/ }
                    }

                    FormField {
                        id: middleNameField
                        objectName: "studentMiddleName"
                        Layout.fillWidth: true
                        label: "Отчество (при наличии)"
                        enabled: AuthController.isAdmin
                        maximumLength: 50
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё-]*$/ }
                    }

                    FormField {
                        id: recordBookField
                        objectName: "studentRecordBook"
                        Layout.fillWidth: true
                        label: "Номер зачётной книжки"
                        hint: "От 6 до 8 цифр"
                        enabled: AuthController.isAdmin
                        maximumLength: 8
                        validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                        onAccepted: page.save()
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: AuthController.isAdmin

                        AppButton {
                            objectName: "studentSaveButton"
                            Layout.fillWidth: true
                            kind: "primary"
                            text: page.editedId > 0 ? "Сохранить" : "Добавить"
                            onClicked: page.save()
                        }
                        AppButton {
                            text: "Очистить"
                            onClicked: page.clearForm()
                        }
                    }

                    AppButton {
                        Layout.fillWidth: true
                        visible: AuthController.isAdmin && page.editedId > 0
                        kind: "danger"
                        text: "Удалить студента"
                        onClicked: deleteDialog.ask("Удаление студента",
                                                    "Студент " + lastNameField.text + " " + firstNameField.text
                                                    + " и все его отметки будут удалены. Продолжить?")
                    }
                }
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog
        onConfirmed: {
            const result = StudentController.remove(page.editedId)
            messageBar.showResult(result)
            if (result.ok)
                page.clearForm()
        }
    }
}
