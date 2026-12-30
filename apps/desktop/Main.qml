pragma ComponentBehavior: Bound
import QtQuick
// Include the controls plugin used to create attached tooltips in deployed builds.
import QtQuick.Controls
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
    readonly property bool ownFrame: Qt.platform.os === "windows"
    readonly property int cornerRadius: 20
    readonly property int frameRadius: rounded ? cornerRadius : 0
    flags: ownFrame ? Qt.Window | Qt.FramelessWindowHint : Qt.Window
    header: WindowBar {
        id: bar
        host: root
        cornerRadius: root.frameRadius
        visible: root.visibility !== Window.FullScreen
        customFrame: root.ownFrame
        streaming: viewer.streaming
        viewing: viewer.running
        onHalt: root.stop()
    }
    onClosing: event => {
        rememberSize()
        if (!setup.visible && DesktopService.minimizeToTray()) {
            event.accepted = false
            return
        }
        root.stop()
        if (DesktopService.autoUpdate) DesktopService.install(false)
    }
    FirstRun { id: setup; objectName: "initialSetup"; anchors.centerIn: parent }
    readonly property var trayLabels: [
        bar.status,
        Theme.t("Open Dualink","Dualinkを開く"), Theme.t("Stop all","すべて停止"), Theme.t("Quit","終了")]
    onTrayLabelsChanged: DesktopService.setTrayLabels(trayLabels)
    Connections {
        target: DesktopService
        function onStopRequested(): void { root.stop() }
        function onSetupRequested(): void { setup.open() }
        function onExitRequested(): void {
            root.rememberSize()
            root.stop()
            if (DesktopService.autoUpdate) DesktopService.install(false)
            Qt.quit()
        }
    }
    readonly property bool rounded: ownFrame && visibility !== Window.Maximized && visibility !== Window.FullScreen
    color: "transparent"
    background: Rectangle {
        color: Theme.bg
        radius: root.frameRadius
        Image {
            visible: root.page !== 0
            anchors.fill: parent
            anchors.topMargin: 40
            anchors.bottomMargin: 36
            source: "icons/graph.svg"
            fillMode: Image.Tile
            opacity: Theme.dark ? 0.07 : 0.34
        }
    }
    Binding { target: Motion; property: "enabled"; value: Hub.cfg.motion && !Hub.info.review }
    font.pixelSize: Theme.bodySize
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
    readonly property bool waiting: !!Hub.live.state && Hub.live.state !== "idle" && Hub.live.state !== "error"
    readonly property bool watchViewer: viewer.running || gameDelay.running || resumeGame
    onWatchViewerChanged: Hub.run("watchViewer", watchViewer ? "on" : "off")
    property bool resumeGame: false
    property bool startPair: false
    property bool connectingForFiles: false
    Settings {
        id: savedSize
        category: "geometry"
        property int width: 1110
        property int height: 740
    }
    function rememberSize(): void {
        if (root.visibility !== Window.Windowed || Hub.info.review) return
        savedSize.width = root.width
        savedSize.height = root.height
    }
    Timer { id: settled; interval: 300; onTriggered: root.rememberSize() }
    onWidthChanged: if (visible) settled.restart()
    onHeightChanged: if (visible) settled.restart()
    function go(index: int): void {
        if (index !== 1) gameDelay.stop()
        if (index !== 2) connectingForFiles=false
        const previous = root.page
        root.page = index
        if (index === 0) home.focusMenu(previous)
    }
    Component.onCompleted: {
        const workWidth = Math.min(Screen.width, Screen.desktopAvailableWidth)
        const workHeight = Math.min(Screen.height, Screen.desktopAvailableHeight)
        const oversized = savedSize.width >= workWidth || savedSize.height >= workHeight
        width = Math.max(minimumWidth, Math.min(oversized ? 1110 : savedSize.width, workWidth - 48))
        height = Math.max(minimumHeight, Math.min(oversized ? 740 : savedSize.height, workHeight - 48))
        DesktopService.setTrayLabels(trayLabels)
        home.focusMenu(1)
    }
    function play(): void {
        root.go(1)
        if (!viewer.running) Qt.callLater(viewer.launchFromHome)
    }
    function remote(pair: bool): void {
        root.go(2)
        if (Hub.live.active) return
        if (viewer.running) {
            root.startPair=pair
            change.toViewer=false
            change.open()
            return
        }
        Hub.run(pair ? "pair" : "listen")
    }
    function readyToLaunch(): void {
        if (!root.resumeGame || root.waiting) return
        root.resumeGame=false
        root.go(1)
        if (!viewer.running) Qt.callLater(viewer.launch)
    }
    function stop(): void {
        root.resumeGame=false
        gameDelay.stop()
        viewer.stopAll()
        Hub.run("stop")
        Hub.set("input", false)
    }
    function review(n: int): void {
        if (!Hub.info.review) return
        if (n === 27) { devices.close(); network.open(); return }
        if (n === 28) { network.previewMenu(); return }
        if (n === 29) { Hub.set("theme",1); return }
        if (n === 30) { network.dismissMenu(); network.close(); appearance.open(); return }
        if (n === 31) { appearance.previewColor(); return }
        if (n === 24) { network.close(); devices.show(true); return }
        if (n === 25) {
            devices.close()
            Hub.addDevice("New 3DS LL · Blue","192.168.100.157")
            Hub.addDevice("2DS · Mint","192.168.100.158")
            Hub.set("deviceMode",3)
            Hub.set("shell2","#20a994")
            return
        }
        if (n === 26) { devices.show(false); return }
        if (n >= 21) {
            viewer.stopAll()
            if (n === 21) { root.go(1); return }
            if (n === 22) { viewer.openSettings(); return }
            if (n === 23) { root.go(0); network.open(); return }
            return
        }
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
        if (n % 7 !== 1) viewer.stopAll()
        root.go(n % 7)
        if (root.page === 1) { viewer.startDemo(); viewer.showDevice() }
    }
    DeviceSettings { id: appearance; anchors.centerIn: parent }
    Devices {
        id: devices
        anchors.centerIn: parent
        activeConnection: root.waiting || viewer.running
        onBeforeChange: root.stop()
        onPairDevice: root.remote(true)
        onNetwork: network.open()
    }
    Dialog {
        enter: Reveal {}
        exit: Dismiss {}
        popupType: Popup.Item
        Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? root.cornerRadius : 0; color: "#7608101c" }
        padding: 22
        background: Sheet { dark: Theme.dark }
        header: Label { text: switchConsole.title; padding: 22; bottomPadding: 2; font.pixelSize: 19; font.bold: true; color: Theme.ink }
        id: switchConsole
        property int choice: -1
        anchors.centerIn: parent
        width: Math.min(425,root.width-40)
        title: Theme.t("Switch device?","本体を切り替えますか？")
        modal: true
        contentItem: Label {
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            text: Theme.t("Stop the current connection and switch to ","現在の接続を終了し、次の本体に切り替えます。\n") + (Hub.info.deviceNames[switchConsole.choice] ?? "")
        }
        footer: RowLayout {
            Item { Layout.fillWidth: true }
            CmdButton { text: Theme.t("Cancel","キャンセル"); onClicked: switchConsole.reject(); Layout.bottomMargin: 18 }
            CmdButton { text: Theme.t("Switch","切り替える"); primary: true; onClicked: switchConsole.accept(); Layout.bottomMargin: 18; Layout.rightMargin: 22 }
        }
        onAccepted: { root.stop(); Hub.selectDevice(choice) }
    }
    NetworkSetup { id: network; anchors.centerIn: parent; hostActive: root.waiting; viewing: viewer.running }
    Dialog {
        enter: Reveal {}
        exit: Dismiss {}
        popupType: Popup.Item
        Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? root.cornerRadius : 0; color: "#7608101c" }
        padding: 22
        background: Sheet { dark: Theme.dark }
        header: Label { text: change.title; padding: 22; bottomPadding: 2; font.pixelSize: 19; font.bold: true; color: Theme.ink }
        id: change
        property bool toViewer: true
        modal: true
        anchors.centerIn: parent
        width: Math.min(450,root.width-44)
        title: toViewer ? Theme.t("Switch to the game?","ゲームに切り替えますか？") : Theme.t("Switch to PC control?","PC 操作に切り替えますか？")
        contentItem: ColumnLayout {
            spacing: 18
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: change.toViewer ? Theme.t("PC sharing will stop. Choose Play on PC on the console and start your game.","PC の共有を停止します。3DS 側で「ゲームを映す」を選び、ゲームを起動してください。")
                    : Theme.t("The game stream will stop. Open Dualink on the console.","ゲーム映像の受信を止めます。3DS 側で Dualink を開いてください。")
            }
            RowLayout {
                Item { Layout.fillWidth: true }
                CmdButton { text: Theme.t("Cancel","キャンセル"); onClicked: change.close() }
                CmdButton {
                    primary: true; text: Theme.t("Switch","切り替える")
                    onClicked: {
                        change.close()
                        if (change.toViewer) {
                            root.resumeGame=true
                            Hub.run("stop")
                            root.readyToLaunch()
                        } else { viewer.stopAll(); root.remote(root.startPair) }
                    }
                }
            }
        }
    }
    Timer {
        id: gameDelay
        interval: 4000
        onTriggered: if (!root.waiting) root.play()
    }
    Shortcut { sequence: "Ctrl+Shift+F12"; context: Qt.ApplicationShortcut; onActivated: root.stop() }
    Connections {
        target: Hub
        function onPanic(): void { root.stop() }
        function onUpdated(): void {
            if (Hub.live.state === "confirm") {
                if (!root.visible) DesktopService.restore()
                root.go(2)
            }
            if (root.connectingForFiles && Hub.live.active && !Hub.info.saveFailed) root.go(5)
            if (Hub.live.state === "idle" && root.page === 2 && !change.visible)
                root.connectingForFiles=false
            root.readyToLaunch()
        }
        function onGameRequested(): void {
            change.close()
            DesktopService.restore()
            root.go(1)
            gameDelay.restart()
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        StackLayout {
            id: pages
            currentIndex: root.page
            onCurrentIndexChanged: {
                if (Motion.enabled && root.visible) slide.restart()
            }
            clip: true
            transform: Translate { id: offset }
            ParallelAnimation {
                id: slide
                NumberAnimation { target: pages; property: "opacity"; from: 0.36; to: 1; duration: 155; easing.type: Easing.OutCubic }
                NumberAnimation { target: offset; property: "y"; from: 9; to: 0; duration: 200; easing.type: Easing.OutCubic }
            }
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.minimumHeight: 0
            Layout.minimumWidth: 0
            Connection {
                id: home
                viewing: viewer.running
                cornerRadius: root.frameRadius
                onNavigate: index => root.go(index)
                onPlay: root.play()
                onControl: { if (root.waiting) root.go(2); else root.remote(!Hub.live.paired) }
                onManage: add => devices.show(add)
                onSelect: index => {
                    if(index === Hub.info.selected || Hub.live.busy || Hub.live.state === "confirm") return
                    if(root.waiting || viewer.running) { switchConsole.choice=index; switchConsole.open() }
                    else Hub.selectDevice(index)
                }
                onConfigureDevice: appearance.open()
                onEditNetwork: network.open()
            }
            ViewerPage {
                id: viewer
                pageIcon: Qt.resolvedUrl("icons/viewer.svg")
                dark: Theme.dark
                language: Theme.language
                peer: Hub.cfg.ip
                volumes: Hub.info.drives
                hostActive: root.waiting
                onRequestSwitch: { change.toViewer=true; change.open() }
                onAddressEdited: address => Hub.set("ip",address)
                onEditNetwork: network.open()
                localIp: Hub.cfg.local
                newModel: Hub.cfg.model === 1 || (Hub.cfg.model === 0 && Theme.detected >= 3)
                deviceModel: Theme.model
                shellColor: Theme.shell
                innerColor: Theme.inside
                lidAngle: Theme.angle
                onConfigureDevice: appearance.open()
            }
            Remote { onRequestStart: pair => root.remote(pair); onEditNetwork: network.open() }
            Controls { onConfigureDevice: appearance.open() }
            Panel {}
            Files {
                onConnectHandheld: {
                    root.connectingForFiles=true
                    if (root.waiting) root.go(2)
                    else root.remote(!Hub.live.paired)
                }
            }
            SettingsPage {}
        }
        MenuDock {
            visible: root.page !== 0
            Layout.fillWidth: true
            current: root.page
            cornerRadius: root.frameRadius
            onNavigate: index => root.go(index)
        }
    }
}
