import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    function activate() {
        StatisticsController.refreshOptions()
        if (groupCombo.currentIndex < 0 && groupCombo.count > 0)
            groupCombo.currentIndex = 0
        if (disciplineCombo.currentIndex < 0 && disciplineCombo.count > 0)
            disciplineCombo.currentIndex = 0
    }

    function build() {
        const fields = { from: fromField, to: toField, threshold: thresholdField }
        for (const key in fields)
            fields[key].errorText = ""
        const groupId = groupCombo.currentIndex >= 0 ? groupCombo.currentValue : 0
        const disciplineId = disciplineCombo.currentIndex >= 0 ? disciplineCombo.currentValue : 0
        const result = StatisticsController.build(groupId || 0, disciplineId || 0, fromField.text, toField.text,
                                                  thresholdField.text)
        if (result.ok)
            messageBar.hide()
        else if (fields[result.field] !== undefined)
            fields[result.field].errorText = result.message
        else
            messageBar.showResult(result)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding
        spacing: 16

        PageHeader {
            Layout.fillWidth: true
            title: "Статистика посещаемости"
            subtitle: StatisticsController.hasReport ? StatisticsController.reportTitle
                                                     : "Сводка по студентам группы за выбранный период"
        }

        Panel {
            Layout.fillWidth: true
            implicitHeight: filterRow.implicitHeight + 28

            RowLayout {
                id: filterRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 14
                spacing: 12

                ColumnLayout {
                    Layout.alignment: Qt.AlignTop
                    spacing: 4
                    FieldLabel { text: "Группа" }
                    AppComboBox {
                        id: groupCombo
                        objectName: "statsGroupCombo"
                        Layout.preferredWidth: 110
                        Layout.minimumWidth: 110
                        model: GroupController.model
                        textRole: "code"
                        valueRole: "id"
                        onCountChanged: if (currentIndex < 0 && count > 0) currentIndex = 0
                    }
                }

                ColumnLayout {
                    Layout.alignment: Qt.AlignTop
                    spacing: 4
                    FieldLabel { text: "Дисциплина" }
                    AppComboBox {
                        id: disciplineCombo
                        objectName: "statsDisciplineCombo"
                        Layout.preferredWidth: 230
                        Layout.minimumWidth: 230
                        model: StatisticsController.disciplineOptions
                        textRole: "name"
                        valueRole: "id"
                        onCountChanged: if (currentIndex < 0 && count > 0) currentIndex = 0
                    }
                }

                FormField {
                    id: fromField
                    objectName: "statsFromField"
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 110
                    Layout.minimumWidth: 110
                    label: "С"
                    text: StatisticsController.semesterStartText()
                    maximumLength: 10
                    validator: RegularExpressionValidator { regularExpression: /^[0-9.]*$/ }
                }

                FormField {
                    id: toField
                    objectName: "statsToField"
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 110
                    Layout.minimumWidth: 110
                    label: "По"
                    text: StatisticsController.todayText()
                    maximumLength: 10
                    validator: RegularExpressionValidator { regularExpression: /^[0-9.]*$/ }
                }

                FormField {
                    id: thresholdField
                    objectName: "statsThresholdField"
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 80
                    Layout.minimumWidth: 80
                    label: "Порог, %"
                    text: "75"
                    maximumLength: 3
                    validator: RegularExpressionValidator { regularExpression: /^[0-9]*$/ }
                    onAccepted: page.build()
                }

                Item { Layout.fillWidth: true }

                ColumnLayout {
                    Layout.alignment: Qt.AlignTop
                    spacing: 4
                    FieldLabel { text: " " }
                    RowLayout {
                        spacing: 8
                        AppButton {
                            objectName: "statsBuildButton"
                            kind: "primary"
                            text: "Сформировать"
                            onClicked: page.build()
                        }
                        AppButton {
                            objectName: "statsExportButton"
                            text: "Экспорт CSV"
                            enabled: StatisticsController.hasReport
                            onClicked: messageBar.showResult(StatisticsController.exportCsv())
                        }
                    }
                }
            }
        }

        MessageBar {
            id: messageBar
            objectName: "statisticsMessage"
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            visible: StatisticsController.hasReport

            SummaryTile {
                Layout.fillWidth: true
                caption: "Проведено занятий"
                value: StatisticsController.lessonsCount
            }
            SummaryTile {
                Layout.fillWidth: true
                caption: "Средняя посещаемость"
                value: StatisticsController.averagePercentText
            }
            SummaryTile {
                Layout.fillWidth: true
                caption: "Ниже порога " + thresholdField.text + " %"
                value: StatisticsController.belowThresholdCount
                valueColor: StatisticsController.belowThresholdCount > 0 ? Theme.danger : Theme.text
            }
            SummaryTile {
                Layout.fillWidth: true
                caption: "Пропущено часов"
                value: StatisticsController.missedHours
            }
        }

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 1
                spacing: 0

                TableHeader {
                    Layout.fillWidth: true
                    HeaderCell { text: "№"; columnWidth: 28 }
                    HeaderCell { text: "ФИО студента" }
                    HeaderCell { text: "Отметок"; columnWidth: 64 }
                    HeaderCell { text: "Был"; columnWidth: 50 }
                    HeaderCell { text: "Опоздал"; columnWidth: 64 }
                    HeaderCell { text: "Не был"; columnWidth: 56 }
                    HeaderCell { text: "Уважит."; columnWidth: 64 }
                    HeaderCell { text: "Посещаемость"; columnWidth: 210 }
                }

                ListView {
                    id: statsList
                    objectName: "statsList"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: StatisticsController.model
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}

                    delegate: TableRow {
                        width: ListView.view.width
                        rowIndex: index
                        highlighted: model.belowThreshold

                        Cell { text: model.number; columnWidth: 28; color: Theme.textMuted }
                        Cell { text: model.studentName }
                        Cell { text: model.total; columnWidth: 64 }
                        Cell { text: model.present; columnWidth: 50 }
                        Cell { text: model.late; columnWidth: 64 }
                        Cell { text: model.absent; columnWidth: 56; color: model.absent > 0 ? Theme.danger : Theme.text }
                        Cell { text: model.excused; columnWidth: 64 }

                        RowLayout {
                            Layout.preferredWidth: 210
                            Layout.fillWidth: false
                            spacing: 8

                            Rectangle {
                                Layout.preferredWidth: 140
                                Layout.preferredHeight: 8
                                radius: 2
                                color: "#e6e9ed"

                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, model.percent / 100))
                                    height: parent.height
                                    radius: 2
                                    color: model.belowThreshold ? Theme.danger : Theme.primary
                                }
                            }
                            Cell {
                                Layout.fillWidth: true
                                text: model.percentText
                                font.weight: model.belowThreshold ? Font.DemiBold : Font.Normal
                                color: model.belowThreshold ? Theme.danger : Theme.text
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                    }

                    EmptyState {
                        visible: statsList.count === 0
                        text: StatisticsController.hasReport ? "В группе нет студентов"
                                                             : "Задайте параметры и нажмите «Сформировать»"
                    }
                }
            }
        }
    }
}
