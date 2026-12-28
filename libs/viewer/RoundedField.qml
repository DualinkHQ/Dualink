import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    property bool dark: palette.base.hslLightness < 0.48
    property bool invalid: false
    selectByMouse: true
    hoverEnabled: true
    color: dark ? "#f2f5fb" : "#172238"
    selectionColor: dark ? "#155e83" : "#afefff"
    selectedTextColor: dark ? "white" : "#11354d"
    placeholderTextColor: dark ? "#acc2d6" : "#526c81"
    leftPadding: 14
    rightPadding: 14
    verticalAlignment: TextInput.AlignVCenter
    implicitWidth: 160
    implicitHeight: Math.max(42,contentHeight+16)
    opacity: enabled ? 1 : 0.52
    background: Rectangle {
        radius: Math.min(11,height/2)
        gradient: Gradient {
            GradientStop { position: 0; color: field.dark ? "#091624" : "#dce8f1" }
            GradientStop { position: 0.17; color: field.dark ? "#0f2033" : "#ffffff" }
            GradientStop { position: 1; color: field.dark ? "#102439" : "#ffffff" }
        }
        border.width: field.activeFocus || field.invalid ? 2 : 1
        border.color: field.invalid ? (field.dark ? "#ff9489" : "#bf362f")
            : field.activeFocus ? (field.dark ? "#53f4d3" : "#008a86")
            : field.hovered ? (field.dark ? "#80d7ee" : "#47a3b7")
            : field.dark ? "#496781" : "#a1b7c9"
        Behavior on border.color { enabled: Motion.enabled; ColorAnimation { duration: 110 } }
    }
}
