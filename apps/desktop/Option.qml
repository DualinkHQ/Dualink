import QtQuick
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
        Layout.preferredWidth: Math.max(150,root.width * 0.31)
        text: root.label
        color: Theme.ink
        elide: Text.ElideRight
    }
    Item { Layout.fillWidth: true; visible: root.kind === "switch" }
    Switch {
        id: toggle
        visible: root.kind === "switch"
        Accessible.name: root.label
        checked: !!root.value
        onClicked: root.save(checked)
        implicitWidth: 48
        implicitHeight: 34
        opacity: enabled ? 1 : 0.48
        indicator: Rectangle {
            width: 44; height: 25; radius: 13
            anchors.centerIn: parent
            color: toggle.checked ? Theme.main : Theme.dark ? "#505867" : "#a9b2bf"
            border.color: toggle.visualFocus ? Theme.blue : "transparent"
            border.width: 2
            Rectangle {
                x: 3 + toggle.visualPosition * 19
                y: 3
                width: 19; height: 19; radius: 10; color: "white"
                Behavior on x { enabled: Hub.cfg.motion && !toggle.down; NumberAnimation { duration: 110 } }
            }
        }
    }
    ComboBox {
        id: dropdown
        visible: root.kind === "choice"
        Layout.fillWidth: true
        Layout.minimumWidth: 60
        Accessible.name: root.label
        model: root.choices
        currentIndex: visible ? Number(root.value ?? 0) : -1
        onActivated: index => root.save(index)
        background: Rectangle {
            implicitHeight: 39; radius: 7; color: Theme.side
            border.width: dropdown.visualFocus ? 2 : 1
            border.color: dropdown.visualFocus ? Theme.blue : Theme.rule
        }
        indicator: Text {
            x: dropdown.width - width - 12
            y: (dropdown.height-height)/2-2
            text: "⌄"; font.pixelSize: 19; color: Theme.dim
        }
    }
    TextField {
        visible: root.kind === "text" || root.kind === "number"
        Layout.fillWidth: true
        Accessible.name: root.label
        placeholderText: root.hint
        text: visible ? (root.value ?? "") : ""
        selectByMouse: true
        maximumLength: 512
        onEditingFinished: root.save(root.kind === "number" ? Math.max(root.low,Math.min(root.high,parseInt(text)||0)) : text)
    }
    Slider {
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
