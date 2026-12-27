pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore

Item {
    id: page

    property bool japanese: false
    property bool dark: false
    property bool newModel: false
    property string peer
    property string localIp
    property bool demo: false
    property string note
    readonly property color ink: dark ? "#f4f6fa" : "#172439"
    readonly property color muted: dark ? "#a7b2c6" : "#53617a"
    readonly property bool running: session.link > 0 && session.link !== 6 && session.link !== 7
    readonly property bool large: width >= 780
    readonly property string protocolName: ["JPEG Compat", "JPEG RS", "JPEG RS Delta"][session.metrics.mode] || ""
    readonly property string stateText: japanese
        ? ["未接続", "配信を待っています", "接続中", "受信中", "映像が届きません。IP と配信設定を確認してください。",
           "TCP 8000 に再接続中", "接続設定で LAN と実機の IPv4 を選択してください。", "UDP ポートを使用できません。", "映像形式またはパケットを確認してください。"][session.link]
        : ["Disconnected", "Waiting for a stream", "Connecting", "Receiving", "No video. Check the address and stream settings.",
           "Retrying TCP 8000", "Select a LAN interface and the console IPv4 address in Connections.", "UDP port unavailable.", "Check stream format and packets."][session.link]
    readonly property string audioText: japanese
        ? ["音声オフ", "音声待機", "無音", "音声受信", "再生不可", "入力エラー", "音源非対応"][session.audio]
        : ["Audio off", "Waiting for audio", "Silence", "Audio in", "No output", "Input error", "Unsupported input"][session.audio]

    function label(en: string, ja: string): string { return japanese ? ja : en }
    function startDemo(): void {
        stopAll()
        demo = true
        session.start({demo: true})
    }
    function stopAll(): void {
        options.close()
        topView.hide()
        bottomView.hide()
        session.stop()
        demo = false
    }
    function launch(): void {
        stopAll()
        session.start(options.configuration())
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
    onPeerChanged: if (running && !demo) stopAll()
    onLocalIpChanged: if (running && !demo) stopAll()
    onNewModelChanged: if (running && !demo) stopAll()
    onVisibleChanged: if (!visible && session.armed) session.arm(false)

    GameMonitor {
        id: session
        objectName: "gameMonitor"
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
        objectName: "viewerOptions"
        japanese: page.japanese
        dark: page.dark
        peer: page.peer
        localIp: page.localIp
        modern: page.newModel
        monitor: session
    }
    Settings {
        category: "viewer/layout"
        property alias mode: layout.currentIndex
        property alias topWidth: topView.width
        property alias topHeight: topView.height
        property alias lowerWidth: bottomView.width
        property alias lowerHeight: bottomView.height
    }

    component ScreenWindow: Window {
        id: screenWindow
        required property int panel
        property bool combined: false
        flags: Qt.Window | Qt.FramelessWindowHint
        color: "#07090e"
        width: panel === 0 ? 800 : 640
        height: 480
        minimumWidth: 160
        minimumHeight: 120
        title: "Dualink · " + (page.demo ? "DEMO · " : "")
            + (combined ? page.label("Viewer", "ビューア") : panel ? page.label("Touch", "下画面") : page.label("Top", "上画面"))
        ViewerStage {
            id: detached
            anchors.fill: parent
            monitor: session
            swapped: options.swapped
            filterMode: options.filterMode
            layoutMode: screenWindow.combined ? layout.currentIndex : 3 + screenWindow.panel
            focus: true
        }
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton | (session.armed ? Qt.NoButton : Qt.LeftButton)
            onPressed: mouse => {
                if (mouse.button === Qt.RightButton)
                    screenWindow.hide()
                else if (mouse.x > width - 22 && mouse.y > height - 22)
                    screenWindow.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
                else
                    screenWindow.startSystemMove()
            }
        }
        Shortcut { sequence: "Escape"; enabled: screenWindow.active; onActivated: screenWindow.hide() }
        Shortcut {
            sequence: "F8"
            enabled: screenWindow.active && !page.demo
            onActivated: { detached.forceActiveFocus(); session.arm(!session.armed) }
        }
        onActiveChanged: if (!active && session.armed) session.arm(false)
    }

    ScreenWindow { id: topView; panel: 0 }
    ScreenWindow { id: bottomView; panel: 1 }
    Shortcut { sequence: "Escape"; enabled: page.visible && session.armed && !topView.active && !bottomView.active; onActivated: session.arm(false) }
    Shortcut { sequence: "F11"; enabled: page.visible && session.ready; onActivated: page.full() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.large ? 24 : 14
        spacing: page.large ? 17 : 12
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: page.label("Game viewer", "ゲームビューア")
                color: page.ink
                font.pixelSize: page.large ? 23 : 18
                font.weight: Font.DemiBold
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            VButton {
                objectName: "viewerSettings"
                dark: page.dark
                text: page.label("Settings", "設定")
                onClicked: {
                    session.arm(false)
                    if (!options.monitor.sources.length)
                        options.monitor.refreshDevices()
                    options.open()
                }
            }
            VButton {
                dark: page.dark
                primary: !page.running
                text: page.running ? page.label("Disconnect", "切断") : page.label("Connect", "接続")
                onClicked: page.running ? page.stopAll() : page.launch()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#0e1523"
            ViewerStage {
                id: stage
                anchors.fill: parent
                anchors.margins: 14
                monitor: session
                layoutMode: layout.currentIndex
                swapped: options.swapped
                filterMode: options.filterMode
                visible: session.ready
            }
            ColumnLayout {
                anchors.centerIn: parent
                visible: !session.ready
                width: Math.min(440, parent.width - 56)
                spacing: 15
                Label {
                    Layout.fillWidth: true
                    text: session.link === 0 ? page.label("Watch your 3DS on this PC", "実機の映像を PC に表示") : page.stateText
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                    color: "#ffffff"
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
                Label {
                    Layout.fillWidth: true
                    text: page.label("Close Dualink on your console, start NTR-HR and enter its IP in Connections. Use a trusted LAN. NTR and Luma traffic is unencrypted.",
                                     "本体の Dualink を終了して NTR-HR を起動し、接続画面で IP を指定します。NTR と Luma は暗号化されないため、信頼できる LAN で使ってください。")
                    color: "#b5c2da"
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
                VButton {
                    Layout.alignment: Qt.AlignHCenter
                    primary: true
                    dark: true
                    text: page.label("Try the demo", "デモを試す")
                    onClicked: page.startDemo()
                }
            }
            Label {
                anchors.centerIn: parent
                visible: session.ready && session.link !== 3
                text: page.stateText
                color: "white"
                padding: 8
                background: Rectangle { radius: 6; color: "#dd111924" }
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
            Layout.fillWidth: true
            spacing: page.large ? 14 : 7
            Rectangle {
                implicitWidth: 8; implicitHeight: 8; radius: 4
                color: page.demo ? "#3479ff" : session.link === 3 ? "#0ca977" : page.muted
            }
            Label {
                text: page.demo ? page.label("Demo", "デモ") : session.link === 3 ? page.protocolName : page.stateText
                color: page.ink
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 48
            }
            Label {
                visible: session.ready
                text: session.metrics.mode < 0 ? "—"
                    : page.label("Top ", "上 ") + session.metrics.top + "    " + page.label("Bottom ", "下 ")
                      + session.metrics.bottom + " fps     " + session.metrics.mbps.toFixed(2) + " Mb/s"
                color: page.muted
            }
            Label {
                visible: page.large && session.ready && !page.demo
                text: page.audioText
                color: page.muted
            }
            VButton {
                visible: session.ready && !page.demo
                focusPolicy: Qt.TabFocus
                dark: page.dark
                primary: session.armed
                text: session.inputFailed ? page.label("Input error", "入力エラー")
                    : session.armed ? (session.gamepad ? "Luma · Pad" : "Luma · Esc") : page.label("Enable input", "入力を有効化")
                hint: page.label("Luma UDP 4950 · delivery unconfirmed", "Luma UDP 4950 · 到達未確認")
                onClicked: page.toggleInput()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            ComboBox {
                id: layout
                objectName: "viewerLayout"
                Layout.preferredWidth: page.large ? 180 : 138
                model: page.japanese ? ["片方を大きく", "縦並び", "横並び", "上画面のみ", "下画面のみ"]
                    : ["Focus", "Stacked", "Side by side", "Top only", "Bottom only"]
                onActivated: session.arm(false)
                background: Rectangle {
                    radius: 8
                    color: page.dark ? "#292f3c" : "#f0f3f8"
                    border.color: layout.visualFocus ? "#6094fb" : "transparent"
                    border.width: 2
                }
                contentItem: Text {
                    text: layout.displayText
                    leftPadding: 5
                    rightPadding: 24
                    color: page.ink
                    font: layout.font
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }
                indicator: Label {
                    x: layout.width - width - 12
                    y: (layout.height - height) / 2
                    color: page.muted
                    text: "⌄"
                }
                implicitHeight: Math.max(34, contentItem.implicitHeight + 12)
            }
            Item { Layout.fillWidth: true }
            VButton {
                dark: page.dark
                text: page.label("Snapshot", "画像保存")
                enabled: session.ready
                onClicked: page.capture(false)
            }
            VButton {
                dark: page.dark
                enabled: session.ready
                primary: session.movie === 1
                accent: "#c73444"
                text: primary ? page.label("Stop REC", "録画停止") : page.label("Record", "録画")
                onClicked: page.capture(true)
            }
            VButton {
                dark: page.dark
                enabled: session.ready
                text: page.label("Split", "分離")
                hint: page.label("Two OBS windows · right-click to close", "OBS 用の独立画面 · 右クリックで閉じる")
                onClicked: page.separate()
            }
            VButton {
                dark: page.dark
                enabled: session.ready
                text: page.large ? page.label("Full screen", "全画面") : "F11"
                hint: page.label("Esc to exit · F8 for Luma", "Esc で戻る · F8 で Luma 入力")
                onClicked: page.full()
            }
        }
    }
}
