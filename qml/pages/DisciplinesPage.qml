import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    property var editedId: 0

    function activate() {
        DisciplineController.refresh()
    }

    function clearErrors() {
        nameField.errorText = ""
        teacherField.errorText = ""
        hoursField.errorText = ""
    }

    function clearForm() {
        editedId = 0
        nameField.text = ""
        teacherField.text = ""
        hoursField.text = ""
        clearErrors()
    }

    function editDiscipline(row) {
        clearErrors()
        editedId = row.id
        nameField.text = row.name
        teacherField.text = row.teacherName
        hoursField.text = String(row.plannedHours)
    }

    function save() {
        clearErrors()
        const result = DisciplineController.save(editedId, nameField.text, teacherField.text, hoursField.text)
        const fields = { name: nameField, teacher: teacherField, hours: hoursField }
        if (result.ok) {
            messageBar.showResult(result)
            clearForm()
        } else if (fields[result.field] !== undefined) {
            fields[result.field].errorText = result.message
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
            title: "Дисциплины"
            subtitle: "Учебные дисциплины семестра и ведущие преподаватели"
        }

        MessageBar {
            id: messageBar
            objectName: "disciplinesMessage"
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
                        HeaderCell { text: "Название" }
                        HeaderCell { text: "Преподаватель"; columnWidth: 180 }
                        HeaderCell { text: "Часов"; columnWidth: 70 }
                    }

                    ListView {
                        id: disciplineList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: DisciplineController.model
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            rowIndex: index
                            selected: model.id === page.editedId
                            onClicked: page.editDiscipline(DisciplineController.model.get(index))

                            Cell { text: model.name }
                            Cell { text: model.teacherName; columnWidth: 180 }
                            Cell { text: model.plannedHours; columnWidth: 70 }
                        }

                        EmptyState {
                            visible: disciplineList.count === 0
                            text: "Дисциплин пока нет"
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

                    SectionTitle { text: page.editedId > 0 ? "Редактирование" : "Новая дисциплина" }

                    Text {
                        Layout.fillWidth: true
                        visible: !AuthController.isAdmin
                        text: "Изменение дисциплин доступно администратору."
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }

                    FormField {
                        id: nameField
                        objectName: "disciplineNameField"
                        Layout.fillWidth: true
                        label: "Название"
                        enabled: AuthController.isAdmin
                        maximumLength: 100
                    }

                    FormField {
                        id: teacherField
                        objectName: "disciplineTeacherField"
                        Layout.fillWidth: true
                        label: "Преподаватель"
                        placeholderText: "Фамилия И. О."
                        enabled: AuthController.isAdmin
                        maximumLength: 50
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё .-]*$/ }
                    }

                    FormField {
                        id: hoursField
                        objectName: "disciplineHoursField"
                        Layout.fillWidth: true
                        label: "Часов по учебному плану"
                        hint: "От 1 до 500"
                        enabled: AuthController.isAdmin
                        maximumLength: 3
                        validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                        onAccepted: page.save()
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: AuthController.isAdmin

                        AppButton {
                            objectName: "disciplineSaveButton"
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
                        text: "Удалить дисциплину"
                        onClicked: deleteDialog.ask("Удаление дисциплины",
                                                    "Дисциплина «" + nameField.text + "» будет удалена. Продолжить?")
                    }
                }
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog
        onConfirmed: {
            const result = DisciplineController.remove(page.editedId)
            messageBar.showResult(result)
            if (result.ok)
                page.clearForm()
        }
    }
}
