import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
RowLayout {
    id: root
    required property string label
    property string key
    property var choices: []
    property string kind: "switch"
    property real low: 0
    property real high: 100
    property real step: 1
    property string suffix
    property string hint
    property var value: Hub.cfg[key]
    signal edited(var result)
    function save(v: var): void {
        if (key !== "") Hub.set(key,v)
        root.edited(v)
    }
    Layout.fillWidth: true
    spacing: 12
    Label {
        Layout.preferredWidth: root.kind === "switch" ? implicitWidth : Math.round(174 * Theme.scale)
        Layout.fillWidth: root.kind === "switch"
        Layout.minimumWidth: root.kind === "switch" ? 0 : 125
        text: root.label
        color: Theme.ink
        wrapMode: Text.Wrap
    }
    Switch {
        id: toggle
        objectName: root.key ? root.key + "Switch" : ""
        hoverEnabled: true
        padding: 0
        visible: root.kind === "switch"
        Accessible.name: root.label
        checked: !!root.value
        onToggled: root.save(checked)
        implicitWidth: 56
        implicitHeight: 35
        opacity: enabled ? 1 : 0.48
        indicator: Rectangle {
            width: 54; height: 28; radius: 14
            anchors.centerIn: parent
            border.color: toggle.visualFocus ? Theme.blue : toggle.checked ? "#008272" : Theme.dark ? "#637993" : "#869baa"
            border.width: toggle.visualFocus ? 2 : 1
            id: track
            property real progress: toggle.checked ? 1 : 0
            Behavior on progress {
                enabled: toggle.visible && (root.key === "motion" || Motion.enabled)
                NumberAnimation { duration: 175; easing.type: Easing.OutCubic }
            }
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.dark ? "#0c1e30" : "#889eaf" }
                GradientStop { position: 1; color: Theme.dark ? "#435e78" : "#c5d6e0" }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                radius: 13
                opacity: track.progress
                gradient: Gradient {
                    GradientStop { position: 0; color: "#007f75" }
                    GradientStop { position: 1; color: "#11cf96" }
                }
            }
            Glyph {
                x: 6; y: 6
                name: "check"
                ink: "white"
                opacity: Math.max(0, 2 * track.progress - 1)
                width: 16; height: 16
            }
            Glyph {
                x: 32; y: 6
                name: "minus"
                ink: Theme.dark ? "white" : "#425e76"
                opacity: Math.max(0, 1 - 2 * track.progress)
                width: 16; height: 16
            }
            KeySurface {
                x: 3 + (track.width - width - 6) * track.progress
                y: 2
                width: 22; height: 24; radius: 11
                dark: false; hot: toggle.hovered; pressed: toggle.down; focused: false

            }
        }
    }
    DropSelect { dark: Theme.dark;
        id: dropdown
        objectName: root.key ? root.key + "Choice" : ""
        visible: root.kind === "choice"
        Layout.fillWidth: true
        Layout.minimumWidth: 60
        Accessible.name: root.label
        model: root.choices
        currentIndex: visible ? Number(root.value ?? 0) : -1
        onActivated: index => root.save(index)
    }
    RoundedField { dark: Theme.dark;
        visible: root.kind === "text" || root.kind === "number"
        Layout.fillWidth: true
        Accessible.name: root.label
        placeholderText: root.hint
        text: visible ? (root.value ?? "") : ""
        selectByMouse: true
        maximumLength: 512
        onEditingFinished: root.save(root.kind === "number" ? Math.max(root.low,Math.min(root.high,parseInt(text)||0)) : text)
    }
    LevelSlider {
        dark: Theme.dark
        visible: root.kind === "range"
        Layout.fillWidth: true
        Accessible.name: root.label
        from: root.low; to: root.high; stepSize: root.step
        value: visible ? Number(root.value ?? 0) : 0
        onMoved: root.save(value)
    }
    Label {
        Layout.preferredWidth: 78
        visible: root.kind === "range"
        text: visible ? Number(root.value).toFixed(root.step < 1 ? 1 : 0) + root.suffix : ""
        horizontalAlignment: Text.AlignRight
        color: Theme.dim
    }
}
