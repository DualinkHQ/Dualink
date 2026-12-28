pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: body
    required property GameMonitor monitor
    required property int deviceModel
    required property color shellColor
    required property color innerColor
    required property real lidAngle
    required property bool demo
    required property bool dark
    required property bool interactive
    property bool mapping: false
    property bool enhance: true
    property bool fitWindow: false
    property string assignment
    property int selected: -1
    property int held: monitor ? monitor.buttons : 0
    property real zoom: 1
    property real initialYaw: -7
    property real initialPitch: deviceModel === 2 ? 6 : 17
    property real yaw: initialYaw
    property real pitch: initialPitch
    property int pressed: -1
    property int hovered: -1
    signal picked(int button)
    signal contextRequested()
    readonly property alias ready: mesh.ready
    readonly property alias hits: mesh.hits
    function home(): void {
        yaw = initialYaw
        pitch = initialPitch
        zoom = 1
    }
    function release(): void {
        if (monitor && pressed === 24) monitor.tap(0, 0, 320, 240, false)
        if (monitor && pressed >= 0 && pressed < 24) monitor.control(pressed, false)
        pressed = -1
    }
    onDeviceModelChanged: { release(); home() }
    onInteractiveChanged: if (!interactive) release()
    onVisibleChanged: if (!visible) release()
    clip: true
    // Isolate the shell's projected screen nodes so the software renderer
    // applies the parent offset once, including in a nested preview.
    layer.enabled: GraphicsInfo.api === GraphicsInfo.Software
    ShellItem {
        id: mesh
        anchors.fill: parent
        monitor: body.monitor
        modelIndex: body.deviceModel
        shell: body.shellColor
        interior: body.innerColor
        angle: body.lidAngle
        yaw: body.yaw
        pitch: body.pitch
        fitWindow: body.fitWindow
        zoom: body.fitWindow ? 1 : body.zoom
        mapping: body.mapping
        assignment: body.assignment
        smooth: body.enhance
    }
    Repeater {
        model: mesh.hits
        delegate: Rectangle {
            required property var modelData
            readonly property int button: modelData.id
            readonly property bool active: !!(body.held & (1 << button)) || button === body.pressed
            readonly property bool chosen: body.mapping && body.selected === button
            visible: active || chosen || (button === body.hovered && (body.mapping || body.interactive))
            color: active ? "#854bfcdd" : chosen ? "#46468bff" : "#42ffffff"
            border.color: active ? "#76ffe0" : "#87bcff"
            border.width: 2
            width: modelData.w * body.width + 5
            height: modelData.h * body.height + 5
            x: modelData.x * body.width - width / 2
            y: modelData.y * body.height - height / 2
            radius: Math.min(width,height) * 0.45
            rotation: modelData.tilt
        }
    }
    MouseArea {
        id: orbit
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: body.fitWindow ? Qt.LeftButton : Qt.LeftButton | Qt.RightButton
        property real originX
        property real originY
        property real startYaw
        property real startPitch
        property bool rotating: false
        property bool dragged: false
        cursorShape: rotating ? Qt.ClosedHandCursor : body.hovered >= 0 && (body.interactive || body.mapping) ? Qt.PointingHandCursor : Qt.OpenHandCursor
        onPressed: e => {
            const hit = mesh.hitAt(e.x,e.y)
            if (e.button === Qt.LeftButton && hit >= 0 && hit < 24 && (body.mapping || body.interactive)) {
                body.pressed = hit
                if (body.mapping) body.picked(hit)
                else if (body.monitor) body.monitor.control(hit,true)
            } else if (e.button === Qt.LeftButton && hit === 24 && body.interactive && body.monitor) {
                body.pressed = 24
                const p = mesh.touch(e.x,e.y)
                body.monitor.tap(p.x,p.y,320,240,true)
            } else {
                rotating = true
                dragged = false
                originX = e.x
                originY = e.y
                startYaw = body.yaw
                startPitch = body.pitch
            }
        }
        onPositionChanged: e => {
            body.hovered = mesh.hitAt(e.x,e.y)
            if (rotating) {
                if (!dragged && Math.hypot(e.x-originX, e.y-originY) < 5)
                    return
                dragged = true
                body.yaw = Math.max(-170,Math.min(170,startYaw - (e.x-originX)*0.42))
                body.pitch = Math.max(-42,Math.min(76,startPitch - (e.y-originY)*0.36))
            } else if (body.pressed === 24 && body.monitor) {
                const p = mesh.touch(e.x,e.y)
                body.monitor.tap(p.x,p.y,320,240,true)
            }
        }
        onReleased: e => {
            const context = rotating && e.button === Qt.RightButton && !dragged
                && Math.hypot(e.x-originX, e.y-originY) < 5
            rotating = false
            body.release()
            if (context)
                body.contextRequested()
        }
        onCanceled: { rotating = false; body.release() }
        onExited: body.hovered = -1
        onDoubleClicked: e => { if (mesh.hitAt(e.x,e.y) < 0) body.home() }
        onWheel: w => {
            if (body.fitWindow) {
                w.accepted = false
                return
            }
            body.zoom = Math.max(0.6,Math.min(2.4,body.zoom * Math.pow(1.11,w.angleDelta.y/120)))
            w.accepted = true
        }
    }
}
