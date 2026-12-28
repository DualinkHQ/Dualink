import QtQuick

Item {
    id: stage
    required property GameMonitor monitor
    required property int layoutMode
    required property int filterMode
    required property bool swapped
    property Component deviceVisual
    readonly property bool device: layoutMode === 5
    readonly property DeviceView modelItem: shell.item as DeviceView
    readonly property bool deviceReady: device && shell.status === Loader.Ready && !!modelItem && modelItem.ready

    readonly property bool vertical: layoutMode === 1
    readonly property bool both: layoutMode <= 2
    readonly property int first: both ? Number(swapped) : layoutMode - 3
    readonly property real w1: first ? 320 : 400
    readonly property real w2: first ? 400 : 320
    readonly property real gap: both ? Math.min(width, height) * 0.024 : 0
    readonly property real scale2: layoutMode === 0 ? 0.60 : 1.0
    // The gap is 2.4% of the short side. Keep the detached window tight
    // around the same layout, including the smaller screen in Focus.
    readonly property real contentRatio: vertical ? 400 / (480 + 400 * 0.024)
        : (w1 + (both ? w2 * scale2 + 240 * 0.024 : 0)) / 240
    readonly property real unit: vertical ? Math.min((height - gap) / 480, width / 400)
                                  : Math.min(height / 240, (width - gap) / (w1 + (both ? w2 * scale2 : 0)))
    readonly property real extent: unit * (w1 + (both ? w2 * scale2 : 0)) + gap

    Keys.onPressed: event => {
        if (stage.monitor.armed && event.key !== Qt.Key_Escape && event.key !== Qt.Key_F11
                && event.key !== Qt.Key_F8 && !event.modifiers) {
            if (!event.isAutoRepeat)
                stage.monitor.press(event.key, true)
            event.accepted = true
        }
    }
    Keys.onReleased: event => {
        if (stage.monitor.armed && !event.isAutoRepeat)
            stage.monitor.press(event.key, false)
    }
    onActiveFocusChanged: {
        if (!activeFocus && monitor.armed)
            monitor.arm(false)
    }

    ViewerSurface {
        objectName: "primarySurface"
        visible: !stage.device
        width: stage.unit * stage.w1
        height: stage.unit * 240
        x: stage.vertical ? (stage.width - width) / 2 : (stage.width - stage.extent) / 2
        y: stage.vertical ? stage.height / 2 - stage.gap / 2 - height : (stage.height - height) / 2
        panel: stage.first
        monitor: stage.monitor
        filterMode: stage.filterMode
    }
    Loader {
        id: shell
        objectName: "deviceLoader"
        anchors.fill: parent
        active: stage.device && stage.visible
        sourceComponent: stage.deviceVisual
    }
    ViewerSurface {
        objectName: "secondarySurface"
        visible: stage.both
        width: stage.unit * stage.w2 * stage.scale2
        height: stage.unit * 240 * stage.scale2
        x: stage.vertical ? (stage.width - width) / 2 : (stage.width + stage.extent) / 2 - width
        y: stage.vertical ? (stage.height + stage.gap) / 2 : (stage.height - height) / 2
        panel: 1 - stage.first
        monitor: stage.monitor
        filterMode: stage.filterMode
    }
}
