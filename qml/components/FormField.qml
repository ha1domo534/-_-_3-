import QtQuick
import QtQuick.Layouts
import "KeyboardLayout.js" as KeyboardLayout

// Подпись, поле ввода и строка с подсказкой или текстом ошибки.
ColumnLayout {
    id: root

    property alias label: labelItem.text
    property alias text: input.text
    property alias input: input
    property alias placeholderText: input.placeholderText
    property alias maximumLength: input.maximumLength
    property alias validator: input.validator
    property alias echoMode: input.echoMode
    property alias readOnly: input.readOnly
    property string hint: ""
    property string errorText: ""
    // "login" — латиница в нижнем регистре, "password" — латиница; кириллица
    // переводится по положению клавиш, чтобы ввод работал при русской раскладке.
    property string inputKind: "text"

    function convertInput() {
        if (inputKind !== "login" && inputKind !== "password")
            return
        const converted = inputKind === "login" ? KeyboardLayout.toLogin(input.text)
                                                : KeyboardLayout.toLatinKeys(input.text)
        if (converted !== input.text) {
            const shift = input.text.length - converted.length
            const cursor = Math.max(0, input.cursorPosition - shift)
            input.text = converted
            input.cursorPosition = Math.min(cursor, converted.length)
        }
    }

    signal accepted()

    function focusInput() {
        input.forceActiveFocus()
    }

    spacing: 4

    FieldLabel {
        id: labelItem
        Layout.fillWidth: true
    }

    AppTextField {
        id: input
        Layout.fillWidth: true
        hasError: root.errorText.length > 0
        onTextEdited: {
            root.errorText = ""
            root.convertInput()
        }
        onAccepted: root.accepted()
    }

    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.errorText.length > 0 ? root.errorText : root.hint
        color: root.errorText.length > 0 ? Theme.danger : Theme.textMuted
        font.pixelSize: Theme.fontSizeSmall
        textFormat: Text.PlainText
        wrapMode: Text.WordWrap
    }
}
