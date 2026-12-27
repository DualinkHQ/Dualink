import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control

    property bool dark: false
    property bool primary: false
    property bool subtle: false
    property color accent: "#295fdf"
    property string hint: ""

    implicitWidth: Math.max(34, label.implicitWidth + 22)
    implicitHeight: Math.max(34, label.implicitHeight + 12)
    hoverEnabled: true
    opacity: enabled ? 1 : 0.46
    ToolTip.visible: hint.length > 0 && hovered
    ToolTip.text: hint
    ToolTip.delay: 500
    contentItem: Text {
        id: label
        text: control.text
        textFormat: Text.PlainText
        font.pixelSize: control.font.pixelSize
        color: control.primary ? "white" : control.dark ? "#e7ebf3" : "#253046"
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 8
        color: control.primary ? (control.down ? Qt.darker(control.accent, 1.15) : control.accent)
              : control.down || control.hovered ? (control.dark ? "#374255" : "#e3eaf9")
              : control.subtle ? "transparent" : control.dark ? "#292f3c" : "#f0f3f8"
        border.width: control.visualFocus ? 2 : 0
        border.color: control.primary ? "#b0d9ff" : "#6094fb"
    }
}
