import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: row
    required property GameMonitor monitor
    required property int language
    function t(en: string, ja: string): string { return I18n.text(language,en,ja) }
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
        RoundedField { dark: row.dark;
            id: field
            objectName: row.fieldName
            Layout.fillWidth: true
            implicitHeight: Math.max(39, contentHeight + 16)
            leftPadding: 12
            rightPadding: 12
            selectByMouse: true
            inputMethodHints: Qt.ImhPreferNumbers | Qt.ImhNoPredictiveText
            Accessible.name: row.t("3DS IP address","3DS の IP アドレス")
            placeholderText: row.t("e.g. 192.168.1.25","例  192.168.1.25")

            invalid: row.invalid
            onTextEdited: { row.invalid = false; row.saved = false }
            onAccepted: row.commit()
        }
        VButton {
            objectName: row.fieldName + "Apply"
            visible: row.showApply
            enabled: !row.saved || row.value !== row.address
            dark: row.dark
            primary: enabled
            text: row.saved ? (row.t("Applied","適用済み")) : (row.t("Apply","適用"))
            onClicked: row.commit()
        }
    }
    Label {
        objectName: row.fieldName + "Error"
        visible: row.invalid
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        color: row.error
        text: row.t("Enter the local IPv4 address shown on your 3DS.","3DS のローカル IPv4 アドレスを入力してください。")
    }
}
