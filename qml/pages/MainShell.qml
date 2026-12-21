import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Attendance.Backend
import "../components"

// Рабочая область: боковое меню и страницы разделов.
Item {
    id: shell
    objectName: "mainShell"

    property string currentPage: "journal"
    property string pendingPage: ""

    readonly property var sections: [
        { key: "journal", title: "Журнал", adminOnly: false },
        { key: "students", title: "Студенты", adminOnly: false },
        { key: "groups", title: "Группы", adminOnly: false },
        { key: "disciplines", title: "Дисциплины", adminOnly: false },
        { key: "statistics", title: "Статистика", adminOnly: false },
        { key: "users", title: "Пользователи", adminOnly: true },
        { key: "audit", title: "Журнал действий", adminOnly: true }
    ]

    function pageIndex(key) {
        for (let i = 0; i < sections.length; ++i) {
            if (sections[i].key === key)
                return i
        }
        return 0
    }

    function navigateTo(key) {
        if (key === currentPage)
            return
        if (currentPage === "journal" && JournalController.hasUnsavedChanges) {
            pendingPage = key
            leaveDialog.ask("Несохранённые отметки",
                            "Отметки текущего занятия не сохранены. Перейти без сохранения?")
            return
        }
        openPage(key)
    }

    function openPage(key) {
        currentPage = key
        const page = pages.children[pageIndex(key)]
        if (page && page.activate)
            page.activate()
    }

    Component.onCompleted: openPage("journal")

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: 232
            Layout.fillHeight: true
            color: Theme.sidebar

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.margins: 20
                    Layout.bottomMargin: 24
                    spacing: 2

                    Text {
                        text: "Посещаемость"
                        font.pixelSize: 18
                        font.weight: Font.DemiBold
                        color: "#ffffff"
                        textFormat: Text.PlainText
                    }
                    Text {
                        text: "НГТУ · АВТФ"
                        font.pixelSize: Theme.fontSizeSmall
                        color: Theme.sidebarMuted
                        textFormat: Text.PlainText
                    }
                }

                Repeater {
                    model: shell.sections

                    NavButton {
                        required property var modelData
                        Layout.fillWidth: true
                        visible: !modelData.adminOnly || AuthController.isAdmin
                        text: modelData.title
                        active: shell.currentPage === modelData.key
                        onClicked: shell.navigateTo(modelData.key)
                    }
                }

                Item { Layout.fillHeight: true }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: "#2a3542"
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.margins: 20
                    spacing: 10

                    ColumnLayout {
                        spacing: 2
                        Layout.fillWidth: true

                        Text {
                            Layout.fillWidth: true
                            text: AuthController.userFullName
                            font.pixelSize: Theme.fontSize
                            color: "#ffffff"
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: AuthController.roleTitle + " · " + AuthController.userLogin
                            font.pixelSize: Theme.fontSizeSmall
                            color: Theme.sidebarMuted
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                    }

                    RowLayout {
                        spacing: 16

                        Text {
                            text: "Сменить пароль"
                            font.pixelSize: Theme.fontSizeSmall
                            font.underline: passwordArea.containsMouse
                            color: Theme.sidebarAccent
                            textFormat: Text.PlainText
                            MouseArea {
                                id: passwordArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: passwordDialog.openClean()
                            }
                        }
                        Text {
                            objectName: "logoutLink"
                            text: "Выйти"
                            font.pixelSize: Theme.fontSizeSmall
                            font.underline: logoutArea.containsMouse
                            color: Theme.sidebarAccent
                            textFormat: Text.PlainText
                            MouseArea {
                                id: logoutArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (JournalController.hasUnsavedChanges)
                                        logoutDialog.ask("Выход из системы", "Отметки текущего занятия не сохранены. Выйти без сохранения?")
                                    else
                                        AuthController.logout()
                                }
                            }
                        }
                    }
                }
            }
        }

        StackLayout {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: shell.pageIndex(shell.currentPage)

            JournalPage { objectName: "journalPage" }
            StudentsPage { objectName: "studentsPage" }
            GroupsPage { objectName: "groupsPage" }
            DisciplinesPage { objectName: "disciplinesPage" }
            StatisticsPage { objectName: "statisticsPage" }
            UsersPage { objectName: "usersPage" }
            AuditPage { objectName: "auditPage" }
        }
    }

    ConfirmDialog {
        id: leaveDialog
        confirmText: "Перейти"
        onConfirmed: {
            JournalController.closeLesson()
            shell.openPage(shell.pendingPage)
        }
    }

    ConfirmDialog {
        id: logoutDialog
        confirmText: "Выйти"
        onConfirmed: AuthController.logout()
    }

    ChangePasswordDialog {
        id: passwordDialog
    }
}
