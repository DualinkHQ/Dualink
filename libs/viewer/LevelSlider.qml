import QtQuick
import QtQuick.Controls.Basic

Slider {
    id: slider
    property bool dark: palette.base.hslLightness < 0.48
    implicitHeight: 34
    opacity: enabled ? 1 : 0.5
    background: Rectangle {
        x: slider.leftPadding
        y: slider.topPadding + (slider.availableHeight - height) / 2
        width: slider.availableWidth
        height: 9
        radius: 5
        color: slider.dark ? "#132335" : "#cad9e6"
        border.color: slider.dark ? "#415d7a" : "#a4bacb"
        Rectangle {
            width: slider.visualPosition * parent.width
            height: parent.height
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0; color: "#0577bb" }
                GradientStop { position: 1; color: "#19c3ef" }
            }
        }
    }
    handle: KeySurface {
        dark: slider.dark
        focused: slider.visualFocus
        hot: slider.hovered
        pressed: slider.pressed
        implicitWidth: 26; implicitHeight: 28
        radius: 13
        x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
        y: slider.topPadding + (slider.availableHeight - height) / 2
        Rectangle {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: slider.pressed ? 1 : -1
            width: 10; height: 10; radius: 5
            color: slider.dark ? "#5adaff" : "#067ab5"
        }
    }
}
