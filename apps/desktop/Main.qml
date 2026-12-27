import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore
import Dualink.Viewer

ApplicationWindow {
    id: root
    width: 1110
    height: 740
    minimumWidth: 780
    minimumHeight: 560
    visible: true
    title: "Dualink"
    color: Theme.bg
    font.pixelSize: Math.round(14 * Theme.scale)
    palette.window: Theme.bg
    palette.base: Theme.bg
    palette.text: Theme.ink
    palette.windowText: Theme.ink
    palette.button: Theme.side
    palette.buttonText: Theme.ink
    palette.highlight: Theme.main
    palette.highlightedText: "white"
    palette.placeholderText: Theme.dim
    palette.mid: Theme.rule
    property int page: 0
    Settings {
        category: "geometry"
        property alias width: root.width
        property alias height: root.height
    }
    function go(index: int): void {
        if (index === 1 && root.page !== 1 && Hub.live.state !== "idle")
            Hub.run("stop")
        if (index !== 1 && root.page === 1) viewer.stopAll()
        root.page = index
    }
    function stop(): void {
        viewer.stopAll()
        Hub.run("stop")
        Hub.set("input", false)
    }
    function review(n: int): void {
        if (!Hub.info.review) return
        if (n >= 14) {
            root.width = 1120
            root.height = 760
            if (n === 14) { root.go(1); viewer.startDemo(); viewer.showDevice() }
            if (n === 15) appearance.close()
            Hub.set("deviceMode", n === 14 ? 5 : (n-15)%6 + 1)
            if (n === 14) appearance.open()
            return
        }
        Hub.set("language", n < 7 ? 1 : 2)
        Hub.set("theme", n < 7 ? 1 : 2)
        root.width = n % 7 === 6 ? 790 : n % 7 === 5 ? 1520 : 1120
        root.height = n % 7 === 6 ? 570 : 740
        root.go(n % 7)
        if (root.page === 1) { viewer.startDemo(); viewer.showDevice() }
    }
    DeviceSettings { id: appearance; anchors.centerIn: parent }
    Shortcut { sequence: "Ctrl+Shift+F12"; context: Qt.ApplicationShortcut; onActivated: root.stop() }
    Connections {
        target: Hub
        function onPanic(): void { root.stop() }
        function onUpdated(): void { if (Hub.live.state === "confirm") root.go(0) }
    }
    RowLayout {
        anchors.fill: parent
        spacing: 0
        Sidebar {
            Layout.fillHeight: true
            Layout.preferredWidth: root.width < 900 ? 68 : 206
            current: root.page
            onNavigate: index => root.go(index)
            onHalt: root.stop()
        }
        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: Theme.rule }
        StackLayout {
            currentIndex: root.page
            Layout.fillHeight: true
            Layout.fillWidth: true
            Connection { onNavigate: index => root.go(index); onConfigureDevice: appearance.open() }
            ViewerPage {
                id: viewer
                dark: Theme.dark
                japanese: Theme.ja
                peer: Hub.cfg.ip
                localIp: Hub.cfg.local
                newModel: Theme.model >= 3 && (Hub.cfg.model === 1 || (Hub.cfg.model === 0 && (Theme.detected >= 3 || Hub.cfg.deviceMode > 0)))
                deviceModel: Theme.model
                shellColor: Theme.shell
                innerColor: Theme.inside
                lidAngle: Theme.angle
                onConfigureDevice: appearance.open()
            }
            Remote {}
            Controls { onConfigureDevice: appearance.open() }
            Panel {}
            Files {}
            SettingsPage {}
        }
    }
}
