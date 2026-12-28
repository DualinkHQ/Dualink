import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    property bool dark: palette.base.hslLightness < 0.48
    property bool invalid: false
    selectByMouse: true
    hoverEnabled: true
    color: dark ? "#f2f5fb" : "#172238"
    selectionColor: dark ? "#315fa9" : "#c8dcff"
    selectedTextColor: dark ? "white" : "#102347"
    placeholderTextColor: dark ? "#a9b3c4" : "#617188"
    leftPadding: 14
    rightPadding: 14
    verticalAlignment: TextInput.AlignVCenter
    implicitWidth: 160
    implicitHeight: Math.max(42,contentHeight+16)
    opacity: enabled ? 1 : 0.52
    background: Rectangle {
        radius: Math.min(14,height/2)
        color: field.dark ? "#191e27" : "#ffffff"
        border.width: field.activeFocus || field.invalid ? 2 : 1
        border.color: field.invalid ? (field.dark ? "#ff9489" : "#bf362f")
            : field.activeFocus ? (field.dark ? "#88b3ff" : "#3269eb")
            : field.hovered ? (field.dark ? "#7284a3" : "#95a7c4")
            : field.dark ? "#424c60" : "#cbd4e2"
        Behavior on border.color { enabled: Motion.enabled; ColorAnimation { duration: 110 } }
    }
}
