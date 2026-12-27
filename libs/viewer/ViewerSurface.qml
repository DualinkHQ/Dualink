import QtQuick
import QtQuick.Effects

Item {
    id: surface
    required property GameMonitor monitor
    required property int panel
    required property int filterMode
    readonly property real ratio: panel === 0 ? 400 / 240 : 320 / 240

    Item {
        id: display
        width: Math.min(surface.width, surface.height * surface.ratio)
        height: width / surface.ratio
        anchors.centerIn: parent

        GameSurface {
            anchors.fill: parent
            monitor: surface.monitor
            panel: surface.panel
            smooth: surface.filterMode !== 0
            layer.enabled: surface.filterMode === 2
            layer.effect: MultiEffect {
                contrast: 0.09
                saturation: 0.18
            }
        }
        MouseArea {
            anchors.fill: parent
            enabled: surface.panel === 1 && surface.monitor.armed
            cursorShape: Qt.CrossCursor
            onPressed: mouse => surface.monitor.tap(mouse.x, mouse.y, width, height, true)
            onPositionChanged: mouse => {
                if (pressed)
                    surface.monitor.tap(mouse.x, mouse.y, width, height, true)
            }
            onReleased: surface.monitor.tap(0, 0, width, height, false)
            onCanceled: surface.monitor.tap(0, 0, width, height, false)
        }
    }
}
