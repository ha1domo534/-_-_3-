import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

Item {
    id: page

    function activate() {
        UserController.refreshAudit()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding
        spacing: 16

        RowLayout {
            Layout.fillWidth: true

            PageHeader {
                Layout.fillWidth: true
                title: "Журнал действий"
                subtitle: "Входы в систему и изменения данных, последние 300 записей"
            }

            AppButton {
                text: "Обновить"
                onClicked: UserController.refreshAudit()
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
                    HeaderCell { text: "Время"; columnWidth: 150 }
                    HeaderCell { text: "Пользователь"; columnWidth: 120 }
                    HeaderCell { text: "Действие"; columnWidth: 210 }
                    HeaderCell { text: "Подробности" }
                }

                ListView {
                    id: auditList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: UserController.auditModel
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}

                    delegate: TableRow {
                        width: ListView.view.width
                        rowIndex: index
                        highlighted: model.action === "Неудачный вход" || model.action === "Блокировка входа"

                        Cell { text: model.createdAt; columnWidth: 150; color: Theme.textMuted }
                        Cell { text: model.login; columnWidth: 120 }
                        Cell { text: model.action; columnWidth: 210 }
                        Cell { text: model.details; color: Theme.textMuted }
                    }

                    EmptyState {
                        visible: auditList.count === 0
                        text: "Записей нет"
                    }
                }
            }
        }
    }
}
