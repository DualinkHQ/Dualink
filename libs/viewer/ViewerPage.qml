pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore

Item {
    id: page

    component ActionEntry: MenuItem {
        id: entry
        required property string symbol
        implicitHeight: 39
        contentItem: RowLayout {
            spacing: 9
            Glyph { name: entry.symbol; ink: page.ink; Layout.preferredWidth: 17; Layout.preferredHeight: 17 }
            Label { text: entry.text; Layout.fillWidth: true; color: page.ink; elide: Text.ElideRight }
        }
        background: Rectangle {
            radius: 9
            color: entry.highlighted || entry.hovered ? (page.dark ? "#324966" : "#e4eefe") : "transparent"
        }
    }
    property url pageIcon
    // Keep the standalone viewer's existing Japanese toggle.
    property bool japanese: false
    property int language: japanese ? 2 : 1
    property bool dark: false
    property bool newModel: false
    property int deviceModel: 0
    property color shellColor: "#416cca"
    property color innerColor: "#20252f"
    property real lidAngle: 155
    signal configureDevice()
    signal addressEdited(string address)
    signal editNetwork()
    signal requestSwitch()
    property var volumes: []
    property bool hostActive: false
    property bool networkError: false
    property string targetAddress: ""
    readonly property bool streaming: session.link === 3
    property int selectedLayout: 0
    readonly property bool deviceSelected: layout.currentIndex === 5
    readonly property bool deviceReady: floating.visible ? standalone.deviceReady : stage.deviceReady
    readonly property bool onlyDevice: floating.visible
    property string peer
    property string localIp
    property bool demo: false
    property string note
    readonly property color ink: dark ? "#f4f6fa" : "#172439"
    readonly property color muted: dark ? "#a7b2c6" : "#53617a"
    readonly property bool running: session.link > 0 && session.link !== 6 && session.link !== 7
    readonly property bool large: width >= Math.max(900, 60 * soundButton.font.pixelSize)
    readonly property string stateText: {
        if (networkError || session.link === 6)
            return label("Choose the PC network your 3DS is using.", "3DS と同じネットワークを選択してください。")
        if (session.link === 7)
            return label("The receiving port is in use. Choose another in Settings.", "受信ポートを使用中です。設定の詳細から変更できます。")
        if (session.link === 8)
            return label("Try JPEG Compat in Settings, then reconnect.", "設定の詳細で JPEG Compat を選び、再接続してください。")
        if (session.link === 4 || session.link === 5)
            return label("Reconnecting… Check the 3DS IP address and make sure you chose “Play on PC” on the console.",
                         "再接続中です。3DSで「ゲームを映す」を選んだか、IPアドレスが合っているか確認してください。")
        if (session.link === 3)
            return label("Live", "受信中")
        if (session.link === 1 || session.link === 2)
            return label("Waiting for your 3DS…", "3DS の映像を待っています…")
        return label("Disconnected", "未接続")
    }
    function label(en: string, ja: string): string { return I18n.text(language,en,ja) }
    function startDemo(): void {
        stopAll()
        demo = true
        session.start({demo: true})
    }
    function stopPlayback(): void {
        restoreViewer()
        networkError = false
        topView.hide()
        bottomView.hide()
        session.stop()
        demo = false
    }
    function stopAll(): void {
        options.close()
        stopPlayback()
    }
    function applyAddress(value: string): void {
        if (!session.validAddress(value))
            return
        if (value !== targetAddress && running && !demo)
            stopPlayback()
        targetAddress = value
        if (peer !== value)
            addressEdited(value)
    }
    function launchFromHome(): void {
        startPanel.reset()
        launch()
    }
    function launch(): void {
        if (hostActive) {
            requestSwitch()
            return
        }
        if (!startPanel.validate())
            return
        const address = startPanel.target
        applyAddress(address)
        if (!session.availableNetwork(localIp, address)) {
            networkError = true
            editNetwork()
            return
        }
        stopAll()
        const config = options.configuration()
        config.peer = address
        session.start(config)
    }
    function openSettings(): void {
        session.arm(false)
        session.refreshDevices()
        options.open()
    }
    function openSound(): void {
        openSettings()
        options.soundTab()
    }
    function showDevice(): void {
        session.arm(false)
        selectedLayout = 5
        layout.currentIndex = 5
    }
    function deviceOnly(): void {
        showDevice()
        hideUi()
    }
    function hideUi(): void {
        const host = page.Window.window
        if (!host || !host.visible || floating.visible)
            return
        session.arm(false)
        options.close()
        topView.hide()
        bottomView.hide()
        floating.previousState = host.visibility
        floating.mode = layout.currentIndex
        const maxW = page.Screen.desktopAvailableWidth - 32
        const maxH = page.Screen.desktopAvailableHeight - 32
        if (floating.mode === 5) {
            floating.width = Math.min(geometry.deviceWidth, maxW)
            floating.height = Math.min(geometry.deviceHeight, maxH)
        } else {
            const ratio = standalone.contentRatio
            const preferred = Number(geometry.cleanWidths[floating.mode]) || 800
            floating.width = Math.max(floating.minimumWidth, Math.round(Math.min(preferred, maxW, maxH * ratio)))
            floating.height = Math.round(floating.width / ratio)
        }
        floating.x = host.x + (host.width - floating.width) / 2
        floating.y = host.y + (host.height - floating.height) / 2
        floating.showNormal()
        session.sizeDevice(floating, Qt.point(floating.width / 2, floating.height / 2), 0)
        host.hide()
        floating.requestActivate()
        standalone.forceActiveFocus()
    }
    function restoreViewer(): void {
        if (!floating.visible)
            return
        session.arm(false)
        if (floating.mode === 5) {
            geometry.deviceWidth = floating.width
            geometry.deviceHeight = floating.height
        } else {
            const widths = geometry.cleanWidths.slice()
            widths[floating.mode] = floating.width
            geometry.cleanWidths = widths
        }
        const host = page.Window.window
        if (host) {
            if (floating.previousState === Window.Maximized)
                host.showMaximized()
            else if (floating.previousState === Window.FullScreen)
                host.showFullScreen()
            else
                host.showNormal()
            host.requestActivate()
        }
        floating.hide()
        stage.forceActiveFocus()
    }
    function closeOutput(output: QtObject): void {
        session.arm(false)
        if (output === floating) {
            restoreViewer()
            return
        }
        if (output === topView)
            topView.hide()
        else if (output === bottomView)
            bottomView.hide()
        if (page.Window.window)
            page.Window.window.requestActivate()
        stage.forceActiveFocus()
    }
    function capture(record: bool): void {
        const done = session.save(options.directory, record)
        if (!done)
            note = label("Cannot save. Check destination and free space.", "保存先と空き容量を確認してください。")
        else if (session.movie !== 1 || !record)
            note = session.filename
        toast.restart()
    }
    function toggleInput(): void {
        if (!session.armed)
            stage.forceActiveFocus()
        session.arm(!session.armed)
    }
    function full(): void {
        session.arm(false)
        topView.combined = true
        bottomView.hide()
        topView.showFullScreen()
        topView.requestActivate()
    }
    function separate(): void {
        session.arm(false)
        topView.combined = false
        topView.showNormal()
        bottomView.showNormal()
    }
    onPeerChanged: {
        if (peer !== targetAddress && running && !demo)
            stopPlayback()
        targetAddress = peer
        networkError = false
    }
    onLocalIpChanged: {
        if (running && !demo)
            stopPlayback()
        networkError = false
    }
    onNewModelChanged: if (running && !demo) session.setModern(newModel)
    Component.onCompleted: targetAddress = peer
    onDeviceModelChanged: if (session.armed) session.arm(false)
    onVisibleChanged: if (!visible && session.armed) session.arm(false)

    GameMonitor {
        id: session
        objectName: "gameMonitor"
        onExitRequested: output => page.closeOutput(output)
        onToggleRequested: output => {
            if (page.demo || session.link !== 3)
                return
            if (output === floating)
                standalone.forceActiveFocus()
            else if (output === topView)
                topView.focusStage()
            else if (output === bottomView)
                bottomView.focusStage()
            session.arm(!session.armed)
        }
        onStateChanged: {
            if (session.movie === 3)
                page.note = page.label("Recording failed", "録画に失敗しました")
            if (session.movie === 4)
                page.note = page.label("Recording reached the space or file limit", "容量または録画上限に達しました")
        }
    }
    Timer { id: toast; interval: 4300; onTriggered: page.note = "" }
    ViewerOptions {
        id: options
        volumes: page.volumes
        objectName: "viewerOptions"
        language: page.language
        dark: page.dark
        peer: page.targetAddress
        localIp: page.localIp
        onAddressEdited: value => page.applyAddress(value)
        onEditNetwork: { options.close(); page.editNetwork() }
        liveSession: page.running && !page.demo
        onReconnectSound: {
            if (!liveSession || session.movie === 1) return
            const config = options.configuration()
            session.start(config)
            options.close()
        }
        modern: page.newModel
        monitor: session
    }
    Settings {
        id: geometry
        category: "viewer/layout"
        property int deviceWidth: 680
        property int deviceHeight: 720
        property var cleanWidths: [960, 550, 1100, 800, 640]
        property alias mode: page.selectedLayout
        property alias topWidth: topView.width
        property alias topHeight: topView.height
        property alias lowerWidth: bottomView.width
        property alias lowerHeight: bottomView.height
    }

    Component {
        id: consoleVisual
        DeviceView {
            objectName: "viewerDevice"
            monitor: session
            deviceModel: page.deviceModel
            shellColor: page.shellColor
            innerColor: page.innerColor
            lidAngle: page.lidAngle
            dark: page.dark
            demo: page.demo
            enhance: options.filterMode !== 0
            fitWindow: Window.window === floating
            interactive: session.armed && Window.active && !page.demo
            onContextRequested: {
                if (Window.window === floating)
                    Qt.callLater(page.restoreViewer)
                else if (Window.window === topView)
                    Qt.callLater(page.closeOutput, topView)
            }
        }
    }

    Window {
        id: floating
        objectName: "deviceOnlyWindow"
        property int mode: 5
        property int previousState: Window.Windowed
        transientParent: null
        title: "Dualink · " + (page.demo ? "DEMO" : session.armed
            ? page.label("Luma input enabled", "Luma 入力中")
            : mode === 5 ? page.label("Device only", "本体のみ") : page.label("Screens only", "映像のみ"))
        flags: Qt.Window | Qt.FramelessWindowHint | Qt.NoDropShadowWindowHint
        color: "transparent"
        minimumWidth: mode === 5 ? 320 : Math.ceil(Math.max(224, 120 * standalone.contentRatio))
        minimumHeight: mode === 5 ? 280 : Math.round(minimumWidth / standalone.contentRatio)
        Component.onCompleted: session.watchWindow(floating)
        onClosing: event => {
            event.accepted = false
            page.restoreViewer()
        }
        onActiveChanged: if (!active) session.arm(false)
        ViewerStage {
            id: standalone
            objectName: "cleanStage"
            anchors.fill: parent
            monitor: session
            visible: floating.visible
            focus: true
            filterMode: options.filterMode
            swapped: options.swapped
            layoutMode: floating.mode
            deviceVisual: consoleVisual
        }
        MouseArea {
            id: handle
            anchors.fill: parent
            acceptedButtons: Qt.RightButton | Qt.MiddleButton | Qt.LeftButton
            property point origin
            property point globalOrigin
            property bool dragging: false
            property bool moved: false
            onPressed: event => {
                if (event.button === Qt.LeftButton && !(event.modifiers & Qt.AltModifier)) {
                    event.accepted = false
                    return
                }
                handle.origin = Qt.point(floating.x, floating.y)
                handle.globalOrigin = session.dragPosition()
                handle.dragging = true
                handle.moved = false
            }
            onPositionChanged: event => {
                if (!handle.dragging)
                    return
                const p = session.dragPosition()
                if (!handle.moved && Math.hypot(p.x - handle.globalOrigin.x, p.y - handle.globalOrigin.y) < 5)
                    return
                if (!handle.moved)
                    session.arm(false)
                handle.moved = true
                session.moveDevice(floating, Qt.point(handle.origin.x + p.x - handle.globalOrigin.x,
                                                      handle.origin.y + p.y - handle.globalOrigin.y))
            }
            onReleased: event => {
                const restore = handle.dragging && !handle.moved && event.button === Qt.RightButton
                handle.dragging = false
                if (restore)
                    Qt.callLater(page.restoreViewer)
            }
            onCanceled: handle.dragging = false
            onWheel: wheel => {
                const steps = wheel.angleDelta.y ? wheel.angleDelta.y / 120 : wheel.pixelDelta.y / 80
                session.sizeDevice(floating, Qt.point(wheel.x, wheel.y), steps)
                wheel.accepted = true
            }
        }
        ViewerExit {
            anchors.fill: parent
            visible: floating.visible
            language: page.language
            onLeave: page.restoreViewer()
        }
    }

    component ScreenWindow: Window {
        id: screenWindow
        required property int panel
        property bool combined: false
        function focusStage(): void { detached.forceActiveFocus() }
        flags: Qt.Window | Qt.FramelessWindowHint
        color: "#07090e"
        width: panel === 0 ? 800 : 640
        height: 480
        minimumWidth: 160
        minimumHeight: 120
        Component.onCompleted: session.watchWindow(screenWindow)
        title: "Dualink · " + (page.demo ? "DEMO · " : "")
            + (combined ? page.label("Viewer", "ビューア") : panel ? page.label("Touch", "下画面") : page.label("Top", "上画面"))
        ViewerStage {
            id: detached
            anchors.fill: parent
            monitor: session
            swapped: options.swapped
            filterMode: options.filterMode
            layoutMode: screenWindow.combined ? layout.currentIndex : 3 + screenWindow.panel
            deviceVisual: consoleVisual
            visible: screenWindow.visible
            focus: true
        }
        MouseArea {
            anchors.fill: parent
            acceptedButtons: detached.device ? Qt.NoButton : Qt.RightButton | (session.armed ? Qt.NoButton : Qt.LeftButton)
            onPressed: mouse => {
                if (mouse.button === Qt.RightButton)
                    page.closeOutput(screenWindow)
                else if (mouse.x > width - 22 && mouse.y > height - 22)
                    screenWindow.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
                else
                    screenWindow.startSystemMove()
            }
        }
        ViewerExit {
            anchors.fill: parent
            visible: screenWindow.visible && screenWindow.combined
            language: page.language
            onLeave: page.closeOutput(screenWindow)
        }
        onActiveChanged: if (!active && session.armed) session.arm(false)
    }

    ScreenWindow { id: topView; objectName: "fullViewer"; panel: 0 }
    ScreenWindow { id: bottomView; panel: 1 }
    Shortcut { sequence: "Escape"; enabled: page.visible && session.armed && !floating.visible && !topView.active && !bottomView.active; onActivated: session.arm(false) }
    Shortcut { sequence: "F11"; autoRepeat: false; enabled: page.visible && !floating.visible && !topView.visible && session.ready && !options.opened; onActivated: page.full() }
    Shortcut { sequence: "F8"; enabled: page.visible && !floating.visible && !topView.active && !bottomView.active && !options.opened && !page.demo && session.link === 3; onActivated: page.toggleInput() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.large && page.height > 530 ? 24 : 15
        spacing: 15
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Image {
                visible: !!page.pageIcon.toString()
                source: page.pageIcon
                sourceSize: Qt.size(128,128)
                Layout.preferredWidth: page.large ? 44 : 34
                Layout.preferredHeight: Layout.preferredWidth
            }
            Label {
                text: page.label("3DS Mirroring", "3DSミラーリング")
                color: page.ink
                font.pixelSize: page.large ? 25 : 21
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Rectangle {
                visible: session.ready
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: page.demo ? "#3479ff" : session.link === 3 ? "#0ca977" : "#d47b34"
            }
            Label {
                Layout.fillWidth: true
                text: !session.ready ? "" : page.demo ? "DEMO"
                      : session.link === 3 ? page.stateText : page.label("Reconnecting", "再接続中")
                elide: Text.ElideRight
                color: page.muted
            }
            VButton {
                id: soundButton
                objectName: "viewerSound"
                symbol: options.muted || session.audio === 0 && page.running ? "volume-x" : "volume-2"
                dark: page.dark
                text: page.large ? page.label("Sound", "音声") : ""
                Accessible.name: page.label("Game audio", "ゲーム音声")
                hint: page.running ? options.audioStatus : Accessible.name
                onClicked: page.openSound()
            }
            VButton {
                objectName: "viewerSettings"
                symbol: "settings"
                dark: page.dark
                text: page.label("Settings", "設定")
                onClicked: page.openSettings()
            }
            VButton {
                visible: session.ready
                dark: page.dark
                symbol: "unplug"
                text: page.label("Disconnect", "切断")
                onClicked: page.stopAll()
            }
        }

        ViewerStart {
            id: startPanel
            objectName: "viewerStart"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !session.ready
            dark: page.dark
            language: page.language
            monitor: session
            address: page.targetAddress
            stateText: page.stateText
            running: page.running
            networkError: page.networkError || session.link === 6
            preview: consoleVisual
            onRequested: page.launch()
            onCancel: page.stopAll()
            onNetwork: page.editNetwork()
        }
        Rectangle {
            visible: session.ready
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: page.deviceSelected ? "transparent" : "#0e1523"
            Sky {
                anchors.fill: parent
                visible: page.deviceSelected
                dark: page.dark
                radius: 14
            }
            ViewerStage {
                id: stage
                anchors.fill: parent
                anchors.margins: 14
                monitor: session
                layoutMode: layout.currentIndex
                swapped: options.swapped
                filterMode: options.filterMode
                deviceVisual: consoleVisual
                visible: !floating.visible && !(topView.visible && topView.combined)
            }
            Rectangle {
                anchors.centerIn: parent
                visible: session.ready && session.link !== 3
                width: Math.min(440, parent.width - 48)
                height: paused.implicitHeight + 32
                color: "#f00d1320"
                radius: 10
                ColumnLayout {
                    id: paused
                    anchors.centerIn: parent
                    width: parent.width - 36
                    spacing: 12
                    Label {
                        Layout.fillWidth: true
                        color: "white"
                        text: page.stateText
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignHCenter
                    }
                    VButton {
                        Layout.alignment: Qt.AlignHCenter
                        text: page.label("Check connection", "接続先を確認")
                        dark: true
                        onClicked: page.openSettings()
                    }
                }
            }
            Label {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottomMargin: 8
                visible: !!page.note
                text: page.note
                padding: 6
                color: "white"
                background: Rectangle { radius: 5; color: "#dc0d1320" }
            }
        }
        RowLayout {
            visible: session.ready
            Layout.fillWidth: true
            spacing: 8
            DropSelect { dark: page.dark;
                id: layout
                objectName: "viewerLayout"
                savedIndex: page.selectedLayout
                Layout.preferredWidth: page.large ? 180 : 142
                model: [page.label("Focus","片方を大きく"), page.label("Stacked","縦並び"), page.label("Side by side","横並び"), page.label("Top only","上画面のみ"), page.label("Bottom only","下画面のみ"), page.label("3D device","3D 本体")]
                onActivated: index => { page.selectedLayout = index; session.arm(false) }
                implicitHeight: 38
            }
            VButton {
                objectName: "configureConsole"
                visible: page.deviceSelected && page.large
                dark: page.dark
                text: page.label("3D setup", "3D 設定")
                onClicked: { session.arm(false); page.configureDevice() }
            }
            VButton {
                objectName: "onlyConsole"
                dark: page.dark
                symbol: !page.large ? "shrink" : ""
                Accessible.name: page.deviceSelected ? page.label("Device only", "本体のみ") : page.label("Screens only", "映像のみ")
                text: page.large ? Accessible.name : ""
                hint: page.deviceSelected ? page.label("Right drag to move · Left drag to rotate · Wheel to resize · Esc or F11 to return",
                                 "右ドラッグで移動 · 左ドラッグで回転 · ホイールで拡大縮小 · Esc または F11 で戻る")
                    : page.label("Hide the UI · Right drag to move · Wheel to resize · Esc or F11 to return",
                                 "UI を隠す · 右ドラッグで移動 · ホイールで拡大縮小 · Esc または F11 で戻る")
                onClicked: page.hideUi()
            }
            Item { Layout.fillWidth: true }
            VButton {
                visible: !page.demo
                enabled: session.link === 3
                focusPolicy: Qt.TabFocus
                dark: page.dark
                primary: session.armed
                text: session.inputFailed ? page.label("Input error", "入力エラー")
                    : session.armed ? page.label("Stop input", "入力を停止") : page.label("Enable input", "入力を有効化")
                hint: page.label("Requires Luma InputRedirection · F8", "Luma の InputRedirection が必要です · F8")
                onClicked: page.toggleInput()
            }
            VButton {
                dark: page.dark
                visible: session.movie === 1
                primary: true
                accent: "#c73444"
                text: page.label("Stop REC", "録画停止")
                onClicked: page.capture(true)
            }
            VButton {
                dark: page.dark
                symbol: page.large ? "maximize" : ""
                text: page.large ? page.label("Full screen", "全画面") : "F11"
                hint: page.label("Esc or F11 to return · F8 for input", "Esc または F11 で戻る · F8 で入力")
                onClicked: page.full()
            }
            VButton {
                id: more
                objectName: "viewerMore"
                dark: page.dark
                symbol: "ellipsis"
                Accessible.name: page.label("More actions", "その他の操作")
                hint: Accessible.name
                onClicked: { session.arm(false); actions.open() }
                Menu {
                    id: actions
                    popupType: Popup.Item
                    padding: 6
                    enter: Reveal {}
                    exit: Dismiss {}
                    background: Rectangle {
                        color: page.dark ? "#212834" : "#ffffff"
                        border.color: page.dark ? "#424e61" : "#d2dbe9"
                        radius: 14
                        implicitWidth: 200
                    }
                    x: more.width - width
                    y: -height - 6
                    ActionEntry { symbol: "camera"; text: page.label("Save snapshot", "画像を保存"); onTriggered: page.capture(false) }
                    ActionEntry {
                        symbol: "video"
                        text: session.movie === 1 ? page.label("Stop recording", "録画を停止") : page.label("Record", "録画を開始")
                        onTriggered: page.capture(true)
                    }
                    MenuSeparator {}
                    ActionEntry { symbol: "panel-left"; text: page.label("Split windows", "画面を分離"); onTriggered: page.separate() }
                    ActionEntry {
                        symbol: "palette"
                        text: page.label("3D setup", "3D 設定")
                        onTriggered: { page.showDevice(); page.configureDevice() }
                    }
                }
            }
        }
    }
}
