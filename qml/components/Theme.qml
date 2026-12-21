pragma Singleton
import QtQuick

// Единые цвета, размеры и отступы интерфейса.
QtObject {
    readonly property color background: "#f2f3f5"
    readonly property color surface: "#ffffff"
    readonly property color surfaceAlt: "#f8f9fa"
    readonly property color border: "#d5d8dd"
    readonly property color borderStrong: "#a9afb8"
    readonly property color hover: "#eef1f4"
    readonly property color pressed: "#e2e6eb"
    readonly property color selection: "#e1e8f0"

    readonly property color text: "#1d232c"
    readonly property color textMuted: "#5f6873"
    readonly property color textInverse: "#ffffff"

    readonly property color primary: "#1f3a56"
    readonly property color primaryHover: "#284a6d"
    readonly property color primaryPressed: "#172c42"

    readonly property color danger: "#a3302a"
    readonly property color dangerSoft: "#fbeeed"
    readonly property color success: "#2c6a3f"
    readonly property color successSoft: "#edf6ef"
    readonly property color warning: "#8a5b00"
    readonly property color warningSoft: "#fbf4e4"
    readonly property color neutral: "#4f5b69"
    readonly property color neutralSoft: "#edf0f3"

    readonly property color sidebar: "#18212c"
    readonly property color sidebarText: "#c3ccd6"
    readonly property color sidebarMuted: "#7d8896"
    readonly property color sidebarActive: "#263343"
    readonly property color sidebarAccent: "#8fb3d9"

    readonly property int radius: 3
    readonly property int spacing: 12
    readonly property int pagePadding: 24
    readonly property int controlHeight: 34
    readonly property int rowHeight: 36

    readonly property int fontSizeSmall: 12
    readonly property int fontSize: 14
    readonly property int fontSizeLarge: 16
    readonly property int fontSizeTitle: 22

    function statusColor(status) {
        switch (status) {
        case "present": return success
        case "late": return warning
        case "absent": return danger
        case "excused": return neutral
        }
        return textMuted
    }

    function statusSoftColor(status) {
        switch (status) {
        case "present": return successSoft
        case "late": return warningSoft
        case "absent": return dangerSoft
        case "excused": return neutralSoft
        }
        return surfaceAlt
    }
}
