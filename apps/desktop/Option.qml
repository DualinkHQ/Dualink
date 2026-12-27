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
        visible: root.kind === "switch"
        Accessible.name: root.label
        checked: !!root.value
        onClicked: root.save(checked)
    }
    ComboBox {
        visible: root.kind === "choice"
        Layout.fillWidth: true
        Layout.minimumWidth: 60
        Accessible.name: root.label
        model: root.choices
        currentIndex: visible ? Number(root.value ?? 0) : -1
        onActivated: index => root.save(index)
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
