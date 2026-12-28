import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: row
    required property GameMonitor monitor
    required property bool japanese
    required property bool dark
    required property string address
    required property string fieldName
    property bool showApply: true
    property bool invalid: false
    property bool saved: false
    readonly property string value: field.text.trim()
    readonly property color ink: dark ? "#eef2fa" : "#162132"
    readonly property color error: dark ? "#ff978f" : "#af392f"
    signal accepted(string address)

    function reset(): void {
        field.text = address
        invalid = false
        saved = false
    }
    function validate(): bool {
        invalid = !monitor.validAddress(value)
        if (invalid) {
            field.forceActiveFocus()
            field.selectAll()
        }
        return !invalid
    }
    function commit(): void {
        if (validate()) {
            row.accepted(value)
            saved = true
        }
    }
    onAddressChanged: reset()
    Component.onCompleted: reset()
    spacing: 6
    RowLayout {
        spacing: 8
        Layout.fillWidth: true
        TextField {
            id: field
            objectName: row.fieldName
            Layout.fillWidth: true
            implicitHeight: Math.max(39, contentHeight + 16)
            leftPadding: 12
            rightPadding: 12
            selectByMouse: true
            inputMethodHints: Qt.ImhPreferNumbers | Qt.ImhNoPredictiveText
            Accessible.name: row.japanese ? "3DS の IP アドレス" : "3DS IP address"
            placeholderText: row.japanese ? "例  192.168.1.25" : "e.g. 192.168.1.25"
            color: row.ink
            placeholderTextColor: row.dark ? "#9aa8ba" : "#728096"
            background: Rectangle {
                radius: 8
                color: row.dark ? "#191e26" : "white"
                border.width: field.activeFocus || row.invalid ? 2 : 1
                border.color: row.invalid ? row.error : field.activeFocus ? "#4779e6"
                            : row.dark ? "#445068" : "#ccd4e0"
            }
            onTextEdited: { row.invalid = false; row.saved = false }
            onAccepted: row.commit()
        }
        VButton {
            objectName: row.fieldName + "Apply"
            visible: row.showApply
            enabled: !row.saved || row.value !== row.address
            dark: row.dark
            primary: enabled
            text: row.saved ? (row.japanese ? "適用済み" : "Applied") : (row.japanese ? "適用" : "Apply")
            onClicked: row.commit()
        }
    }
    Label {
        objectName: row.fieldName + "Error"
        visible: row.invalid
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        color: row.error
        text: row.japanese ? "3DS のローカル IPv4 アドレスを入力してください。" : "Enter the local IPv4 address shown on your 3DS."
    }
}
