import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

// Журнал посещаемости: выбор группы и дисциплины, список занятий, ведомость.
Item {
    id: page

    readonly property var pairOptions: [
        { value: "1", title: "1 пара, 08:30–10:00" },
        { value: "2", title: "2 пара, 10:10–11:40" },
        { value: "3", title: "3 пара, 11:50–13:20" },
        { value: "4", title: "4 пара, 14:00–15:30" },
        { value: "5", title: "5 пара, 15:40–17:10" },
        { value: "6", title: "6 пара, 17:20–18:50" },
        { value: "7", title: "7 пара, 19:00–20:30" }
    ]

    function activate() {
        if (groupCombo.currentIndex < 0 && groupCombo.count > 0)
            groupCombo.currentIndex = 0
        if (disciplineCombo.currentIndex < 0 && disciplineCombo.count > 0)
            disciplineCombo.currentIndex = 0
        reloadLessons()
    }

    function reloadLessons() {
        const groupId = groupCombo.currentIndex >= 0 ? groupCombo.currentValue : 0
        const disciplineId = disciplineCombo.currentIndex >= 0 ? disciplineCombo.currentValue : 0
        JournalController.selectGroupAndDiscipline(groupId || 0, disciplineId || 0)
    }

    function createLesson() {
        const fields = { date: dateField, topic: topicField }
        for (const key in fields)
            fields[key].errorText = ""
        const result = JournalController.createLesson(dateField.text,
                                                      page.pairOptions[pairCombo.currentIndex].value,
                                                      typeCombo.currentValue, topicField.text)
        if (result.ok) {
            topicField.text = ""
            messageBar.showResult(result)
        } else if (fields[result.field] !== undefined) {
            fields[result.field].errorText = result.message
        } else {
            messageBar.showResult(result)
        }
    }

    function saveSheet() {
        messageBar.showResult(JournalController.saveSheet())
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
                title: "Журнал посещаемости"
                subtitle: "Выберите группу и дисциплину, затем занятие из списка или добавьте новое"
            }

            ColumnLayout {
                spacing: 4
                FieldLabel { text: "Группа" }
                AppComboBox {
                    id: groupCombo
                    objectName: "journalGroupCombo"
                    Layout.preferredWidth: 160
                    model: GroupController.model
                    textRole: "code"
                    valueRole: "id"
                    onActivated: page.reloadLessons()
                    onCountChanged: if (currentIndex < 0 && count > 0) currentIndex = 0
                }
            }

            ColumnLayout {
                spacing: 4
                FieldLabel { text: "Дисциплина" }
                AppComboBox {
                    id: disciplineCombo
                    objectName: "journalDisciplineCombo"
                    Layout.preferredWidth: 300
                    model: DisciplineController.model
                    textRole: "name"
                    valueRole: "id"
                    onActivated: page.reloadLessons()
                    onCountChanged: if (currentIndex < 0 && count > 0) currentIndex = 0
                }
            }
        }

        MessageBar {
            id: messageBar
            objectName: "journalMessage"
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            // Список занятий и форма нового занятия
            Panel {
                Layout.preferredWidth: 310
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 14
                        SectionTitle { text: "Занятия"; Layout.fillWidth: true }
                        Text {
                            text: lessonList.count > 0 ? "всего " + lessonList.count : ""
                            font.pixelSize: Theme.fontSizeSmall
                            color: Theme.textMuted
                            textFormat: Text.PlainText
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                    ListView {
                        id: lessonList
                        objectName: "lessonList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: JournalController.lessonModel
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            implicitHeight: 56
                            rowIndex: index
                            selected: model.id === JournalController.currentLessonId
                            onClicked: JournalController.openLesson(model.id)

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    Layout.fillWidth: true
                                    Cell {
                                        text: model.dateText + ", " + model.weekday
                                        font.weight: Font.DemiBold
                                        columnWidth: 0
                                    }
                                    Cell {
                                        text: model.pairNumber + " пара · " + model.typeTitle
                                        color: Theme.textMuted
                                        font.pixelSize: Theme.fontSizeSmall
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                                Cell {
                                    Layout.fillWidth: true
                                    text: model.topic.length > 0 ? model.topic : model.pairTime
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.fontSizeSmall
                                }
                            }
                        }

                        EmptyState {
                            visible: lessonList.count === 0
                            text: groupCombo.count === 0 || disciplineCombo.count === 0
                                  ? "Нет групп или дисциплин. Их добавляет администратор."
                                  : "Занятий пока нет. Добавьте первое занятие в форме ниже."
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.margins: 14
                        spacing: 10

                        SectionTitle { text: "Новое занятие" }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            FormField {
                                id: dateField
                                objectName: "lessonDateField"
                                Layout.preferredWidth: 120
                                label: "Дата"
                                text: JournalController.todayText()
                                placeholderText: "ДД.ММ.ГГГГ"
                                maximumLength: 10
                                validator: RegularExpressionValidator { regularExpression: /^[0-9.]*$/ }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop
                                spacing: 4
                                FieldLabel { text: "Вид" }
                                AppComboBox {
                                    id: typeCombo
                                    Layout.fillWidth: true
                                    model: JournalController.lessonTypes
                                    textRole: "title"
                                    valueRole: "value"
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            FieldLabel { text: "Пара" }
                            AppComboBox {
                                id: pairCombo
                                Layout.fillWidth: true
                                model: page.pairOptions
                                textRole: "title"
                            }
                        }

                        FormField {
                            id: topicField
                            objectName: "lessonTopicField"
                            Layout.fillWidth: true
                            label: "Тема (необязательно)"
                            maximumLength: 200
                            onAccepted: page.createLesson()
                        }

                        AppButton {
                            objectName: "createLessonButton"
                            Layout.fillWidth: true
                            text: "Добавить занятие"
                            enabled: groupCombo.count > 0 && disciplineCombo.count > 0
                            onClicked: page.createLesson()
                        }
                    }
                }
            }

            // Ведомость выбранного занятия
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 14
                        spacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 120
                            spacing: 2
                            SectionTitle {
                                Layout.fillWidth: true
                                text: JournalController.currentLessonId > 0 ? "Ведомость" : "Ведомость не выбрана"
                            }
                            Text {
                                Layout.fillWidth: true
                                text: JournalController.currentLessonTitle
                                visible: text.length > 0
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.textMuted
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                        }

                        Text {
                            visible: JournalController.currentLessonId > 0
                            text: "Присутствуют " + JournalController.sheetModel.presentCount + " из "
                                  + JournalController.sheetModel.count
                            font.pixelSize: Theme.fontSize
                            color: Theme.text
                            textFormat: Text.PlainText
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 14
                        Layout.rightMargin: 14
                        Layout.bottomMargin: 12
                        visible: JournalController.currentLessonId > 0
                        spacing: 8

                        Item { Layout.fillWidth: true }

                        AppButton {
                            visible: JournalController.currentLessonId > 0
                            text: "Все присутствуют"
                            onClicked: JournalController.sheetModel.setAllStatuses("present")
                        }

                        AppButton {
                            visible: JournalController.currentLessonId > 0
                            kind: "danger"
                            text: "Удалить занятие"
                            onClicked: deleteDialog.ask("Удаление занятия",
                                                        "Занятие и все отметки по нему будут удалены. Продолжить?")
                        }

                        AppButton {
                            objectName: "saveSheetButton"
                            visible: JournalController.currentLessonId > 0
                            kind: "primary"
                            text: JournalController.hasUnsavedChanges ? "Сохранить" : "Сохранено"
                            enabled: JournalController.hasUnsavedChanges
                            onClicked: page.saveSheet()
                        }
                    }

                    TableHeader {
                        Layout.fillWidth: true
                        visible: JournalController.currentLessonId > 0
                        HeaderCell { text: "№"; columnWidth: 24 }
                        HeaderCell { text: "ФИО студента" }
                        HeaderCell { text: "Отметка"; columnWidth: 264 }
                        HeaderCell { text: "Примечание"; columnWidth: 150 }
                    }

                    ListView {
                        id: sheetList
                        objectName: "sheetList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: JournalController.sheetModel
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}

                        delegate: TableRow {
                            width: ListView.view.width
                            implicitHeight: 42
                            rowIndex: index

                            Cell { text: model.number; columnWidth: 24; color: Theme.textMuted }
                            Cell { text: model.studentName }
                            StatusSelector {
                                Layout.preferredWidth: 264
                                Layout.fillWidth: false
                                status: model.status
                                onStatusSelected: (value) => JournalController.sheetModel.setStatus(index, value)
                            }
                            AppTextField {
                                Layout.preferredWidth: 150
                                implicitHeight: 28
                                font.pixelSize: Theme.fontSizeSmall
                                text: model.note
                                maximumLength: 100
                                placeholderText: "—"
                                onEditingFinished: JournalController.sheetModel.setNote(index, text)
                            }
                        }

                        EmptyState {
                            visible: JournalController.currentLessonId === 0
                            text: "Выберите занятие в списке слева, чтобы отметить присутствующих."
                        }
                        EmptyState {
                            visible: JournalController.currentLessonId > 0 && sheetList.count === 0
                            text: "В группе нет студентов."
                        }
                    }
                }
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog
        onConfirmed: messageBar.showResult(JournalController.removeLesson(JournalController.currentLessonId))
    }
}
