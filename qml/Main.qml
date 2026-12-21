import QtQuick
import QtQuick.Controls
import Attendance.Backend
import "components"
import "pages"

ApplicationWindow {
    id: window

    width: 1366
    height: 820
    minimumWidth: 1100
    minimumHeight: 680
    visible: true
    title: "Учёт посещаемости студентов"
    color: Theme.background
    font.pixelSize: Theme.fontSize

    // Экран выбирается по состоянию сессии: первичная настройка, вход или рабочая область.
    Loader {
        id: screenLoader
        objectName: "screenLoader"
        anchors.fill: parent
        sourceComponent: AuthController.needsSetup ? setupScreen
                       : AuthController.loggedIn ? shellScreen
                       : loginScreen
    }

    Component {
        id: setupScreen
        SetupPage {}
    }

    Component {
        id: loginScreen
        LoginPage {}
    }

    Component {
        id: shellScreen
        MainShell {}
    }
}
