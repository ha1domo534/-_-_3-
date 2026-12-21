import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    property var editedId: 0

    function activate() {
        GroupController.refresh()
    }

    function clearForm() {
        editedId = 0
        codeField.text = ""
        courseField.text = ""
        facultyCombo.currentIndex = 0
        codeField.errorText = ""
        courseField.errorText = ""
    }

    function editGroup(row) {
        editedId = row.id
        codeField.text = row.code
        courseField.text = String(row.course)
        facultyCombo.currentIndex = Math.max(0, facultyCombo.find(row.faculty))
        codeField.errorText = ""
        courseField.errorText = ""
    }

    function save() {
        codeField.errorText = ""
        courseField.errorText = ""
        const result = GroupController.save(editedId, codeField.text, courseField.text, facultyCombo.currentText)
        const fields = { code: codeField, course: courseField }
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
            title: "Группы"
            subtitle: "Академические группы и количество студентов"
        }

        MessageBar {
            id: messageBar
            objectName: "groupsMessage"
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
                        HeaderCell { text: "Шифр группы" }
                        HeaderCell { text: "Курс"; columnWidth: 80 }
                        HeaderCell { text: "Факультет"; columnWidth: 120 }
                        HeaderCell { text: "Студентов"; columnWidth: 100 }
                    }

                    ListView {
                        id: groupList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: GroupController.model
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            rowIndex: index
                            selected: model.id === page.editedId
                            onClicked: page.editGroup(GroupController.model.get(index))

                            Cell { text: model.code; font.weight: Font.DemiBold }
                            Cell { text: model.course; columnWidth: 80 }
                            Cell { text: model.faculty; columnWidth: 120 }
                            Cell { text: model.studentCount; columnWidth: 100 }
                        }

                        EmptyState {
                            visible: groupList.count === 0
                            text: "Групп пока нет"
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

                    SectionTitle { text: page.editedId > 0 ? "Редактирование" : "Новая группа" }

                    Text {
                        Layout.fillWidth: true
                        visible: !AuthController.isAdmin
                        text: "Изменение групп доступно администратору."
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }

                    FormField {
                        id: codeField
                        objectName: "groupCodeField"
                        Layout.fillWidth: true
                        label: "Шифр группы"
                        placeholderText: "АБс-526"
                        hint: "Буквы направления, дефис, номер группы"
                        enabled: AuthController.isAdmin
                        maximumLength: 12
                        validator: RegularExpressionValidator { regularExpression: /^[А-ЯЁа-яё0-9-]*$/ }
                    }

                    FormField {
                        id: courseField
                        objectName: "groupCourseField"
                        Layout.fillWidth: true
                        label: "Курс"
                        hint: "От 1 до 6"
                        enabled: AuthController.isAdmin
                        maximumLength: 2
                        validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                        onAccepted: page.save()
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        FieldLabel { text: "Факультет" }
                        AppComboBox {
                            id: facultyCombo
                            Layout.fillWidth: true
                            enabled: AuthController.isAdmin
                            model: GroupController.faculties
                        }
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: AuthController.isAdmin

                        AppButton {
                            objectName: "groupSaveButton"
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
                        text: "Удалить группу"
                        onClicked: deleteDialog.ask("Удаление группы",
                                                    "Группа " + codeField.text + " будет удалена. Продолжить?")
                    }
                }
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog
        onConfirmed: {
            const result = GroupController.remove(page.editedId)
            messageBar.showResult(result)
            if (result.ok)
                page.clearForm()
        }
    }
}
