pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore

Popup {
    popupType: Popup.Item
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: "#7608101c" }
    enter: Reveal {}
    exit: Dismiss {}
    id: box
    required property GameMonitor monitor
    required property bool japanese
    required property bool dark
    required property bool modern
    property var volumes: []
    property string peer
    property string localIp
    signal addressEdited(string address)
    signal editNetwork()
    signal reconnectSound()
    property bool liveSession: false
    property int activeSource: 1
    readonly property bool muted: !playback.checked || level.value === 0
    readonly property string audioStatus: japanese
        ? ["音声オフ", "音声を待っています", "無音", "音声受信中", "再生機器を確認してください", "入力エラー", "音源非対応"][monitor.audio]
        : ["Audio off", "Waiting for audio", "Silence", "Receiving audio", "Check audio output", "Input error", "Unsupported input"][monitor.audio]
    function soundTab(): void {
        tabs.currentIndex = 1
        picturePane.contentItem.contentY = 0
    }
    function applyVolume(): void {
        monitor.setVolume(playback.checked ? Math.round(level.value) : 0)
    }
    onAboutToShow: { tabs.currentIndex = 0; advanced.checked = false; ipField.reset(); streamPane.contentItem.contentY = 0 }
    property url directory: monitor.defaultFolder
    property int filterMode: 1
    property bool swapped: false
    readonly property color ink: dark ? "#eef2fa" : "#162132"
    readonly property var targetNames: ["A", "B", "Select", "Start", "D →", "D ←", "D ↑", "D ↓",
                                        "R", "L", "X", "Y", "", "", "ZL", "ZR",
                                        "◉ →", "◉ ←", "◉ ↑", "◉ ↓", "C →", "C ←", "C ↑", "C ↓"]
    readonly property var padNames: ["—", "B (→)", "A (↓)", "Y (↑)", "X (←)", "RB", "LB", "LT", "RT",
                                     "Back", "Menu", "D →", "D ←", "D ↑", "D ↓",
                                     "LS →", "LS ←", "LS ↑", "LS ↓", "RS →", "RS ←", "RS ↑", "RS ↓"]

    function configuration(): var {
        activeSource = audio.selection
        applyVolume()
        return {
            peer: box.peer, local: box.localIp, modern: box.modern, port: port.value,
            request: request.checked, mode: codec.currentIndex, quality: Math.round(quality.value),
            mbps: bandwidth.value, priority: priority.currentIndex, wide: wide.checked, automatic: autoTune.checked,
            source: activeSource, monitor: activeSource > 0
        }
    }
    function label(en: string, ja: string): string { return japanese ? ja : en }
    function duration(x: real): string { return x < 0 ? "—" : x.toFixed(2) + " ms" }
    function adjust(): void {
        monitor.setQuality(Math.round(quality.value), bandwidth.value, autoTune.checked)
    }
    function preset(value: int, limit: int): void {
        quality.value = value
        bandwidth.value = limit
        adjust()
    }
    component ChoiceCheck: CheckBox {
        id: choice
        spacing: 10
        leftPadding: 0
        indicator: Rectangle {
            width: 20; height: 20
            radius: 6
            y: (choice.height-height)/2
            color: choice.checked ? "#3066dc" : box.dark ? "#181d27" : "white"
            border.color: choice.checked || choice.visualFocus ? "#5484f5" : box.dark ? "#77889d" : "#adbace"
            Glyph {
                anchors.centerIn: parent
                visible: choice.checked
                name: "check"; ink: "white"
                width: 16; height: 16
            }
        }
        contentItem: Text {
            leftPadding: 30; verticalAlignment: Text.AlignVCenter
            color: box.ink; text: choice.text; font: choice.font
            wrapMode: Text.Wrap
        }
    }
    component Stepper: SpinBox {
        id: step
        implicitWidth: 160
        implicitHeight: 39
        leftPadding: 40; rightPadding: 40
        background: Rectangle {
            radius: 12; color: box.dark ? "#191e27" : "#f6f8fc"
            border.color: step.activeFocus ? "#497ff4" : box.dark ? "#424c60" : "#d4dce8"
        }
        contentItem: TextInput {
            text: step.displayText
            color: box.ink
            font: step.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            readOnly: !step.editable
            validator: step.validator
            selectByMouse: true
            inputMethodHints: Qt.ImhDigitsOnly
        }
        up.indicator: Glyph {
            x: step.width-width-1
            y: (step.height-height)/2
            width: 37; height: 37
            name: "plus"; ink: step.up.hovered ? box.palette.highlight : box.ink
            scale: 0.52
        }
        down.indicator: Glyph {
            x: 1; y: (step.height-height)/2
            width: 37; height: 37
            name: "minus"; ink: step.down.hovered ? box.palette.highlight : box.ink
            scale: 0.52
        }
    }
    component PanelTab: TabButton {
        id: tab
        implicitHeight: 34
        contentItem: Label {
            text: tab.text
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: tab.checked ? (box.dark ? "#bad3ff" : "#184ab7") : box.ink
            font.weight: tab.checked ? Font.DemiBold : Font.Normal
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 10
            color: tab.checked ? (box.dark ? "#364a6c" : "#ffffff") : tab.hovered ? (box.dark ? "#2b3546" : "#e4ebf5") : "transparent"
            border.color: tab.visualFocus ? "#497ff4" : "transparent"
            Behavior on color { enabled: Motion.enabled; ColorAnimation { duration: 120 } }
        }
    }
    component Preset: VButton {
        id: presetButton
        required property int jpeg
        required property int rate
        Layout.preferredWidth: 1
        Layout.fillWidth: true
        dark: box.dark
        primary: jpeg === Math.round(quality.value) && rate === bandwidth.value
        hint: box.label("JPEG quality ", "JPEG 画質 ") + jpeg + " · " + rate + " Mib/s"
        onClicked: box.preset(jpeg, rate)
    }

    modal: true
    focus: true
    palette.window: box.dark ? "#20242e" : "#ffffff"
    palette.base: box.dark ? "#181d27" : "#ffffff"
    palette.text: box.ink
    palette.windowText: box.ink
    palette.button: box.dark ? "#323b4b" : "#f0f3f8"
    palette.buttonText: box.ink
    palette.highlight: "#295fdf"
    palette.highlightedText: "white"
    palette.mid: box.dark ? "#53617a" : "#cbd2e0"
    padding: 20
    anchors.centerIn: parent
    width: Math.min(540, parent.width - 30)
    height: Math.min(670, parent.height - 24)
    background: Rectangle {
        radius: 13
        color: box.dark ? "#20242e" : "#ffffff"
        border.color: box.dark ? "#343947" : "#dce0e9"
    }
    Settings {
        category: "viewer"
        property alias filterMode: box.filterMode
        property alias swapped: box.swapped
        property alias directory: box.directory
        property alias stream: codec.currentIndex
        property alias quality: quality.value
        property alias bandwidth: bandwidth.value
        property alias priority: priority.currentIndex
        property alias port: port.value
        property alias automatic: autoTune.checked
        property alias wide: wide.checked
        property alias request: request.checked
        property alias soundLevel: level.value
        property alias listen: playback.checked
    }

    PathPicker {
        id: folder
        objectName: "recordingPicker"
        dark: box.dark
        japanese: box.japanese
        motion: Motion.enabled
        foldersOnly: true
        volumes: box.volumes
        onPicked: value => box.directory=value
    }

    contentItem: ColumnLayout {
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: box.label("Viewer settings", "ビューア設定")
                font.pixelSize: 19
                font.weight: Font.DemiBold
            }
            VButton {
                dark: box.dark
                text: box.label("Done", "閉じる")
                primary: true
                onClicked: box.close()
            }
        }
        TabBar {
            id: tabs
            spacing: 3
            padding: 4
            background: Rectangle { radius: 13; color: box.dark ? "#171c25" : "#ecf0f7" }
            Layout.fillWidth: true
            PanelTab { text: box.label("Stream", "配信") }
            PanelTab { objectName: "displayTab"; text: box.label("Picture & sound", "画面と音") }
            PanelTab { objectName: "inputTab"; text: box.label("Controls", "操作") }
        }
        ScrollView {
            id: streamPane
            visible: tabs.currentIndex === 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: parent.width - 14
                spacing: 12
                Label { text: box.label("3DS IP address", "3DS の IP アドレス"); font.bold: true }
                ConsoleAddress {
                    id: ipField
                    fieldName: "settingsAddress"
                    Layout.fillWidth: true
                    monitor: box.monitor
                    address: box.peer
                    japanese: box.japanese
                    dark: box.dark
                    onAccepted: value => box.addressEdited(value)
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        color: box.dark ? "#b1bfd4" : "#5e697a"
                        text: box.label("PC network", "PC の LAN") + "    " + (box.localIp || box.label("Not selected", "未選択"))
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                    }
                    VButton {
                        objectName: "settingsNetwork"
                        dark: box.dark
                        text: box.label("Change network", "LAN を変更")
                        onClicked: box.editNetwork()
                    }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: box.palette.mid }
                Label { text: box.label("Picture quality", "画質"); font.bold: true }
                RowLayout {
                    enabled: request.checked
                    Layout.fillWidth: true
                    spacing: 7
                    Preset { objectName: "qualityPreset0"; jpeg: 93; rate: 18; text: box.label("Sharp", "くっきり") }
                    Preset { objectName: "qualityPreset1"; jpeg: 82; rate: 12; text: box.label("Balanced", "バランス") }
                    Preset { objectName: "qualityPreset2"; jpeg: 58; rate: 6; text: box.label("Low bandwidth", "軽量") }
                }
                ChoiceCheck {
                    id: autoTune
                    enabled: request.checked
                    text: box.label("Adjust quality automatically", "画質を自動調整")
                    onClicked: box.adjust()
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: box.dark ? "#b1bfd4" : "#5e697a"
                    text: box.monitor.canRequest
                        ? box.label("You can change quality while watching.", "映像を見ながら画質を変更できます。")
                        : box.label("Choose Sharp for detail or Low bandwidth for a slower network.",
                                    "細部を見たいときは「くっきり」、通信が不安定なときは「軽量」を選びます。")
                }
                VButton {
                    id: advanced
                    objectName: "advancedStream"
                    checkable: true
                    dark: box.dark
                    symbol: checked ? "chevron-up" : "chevron-down"
                    text: box.label("Advanced settings", "詳細設定")
                }
                ColumnLayout {
                    visible: advanced.checked
                    Layout.fillWidth: true
                    spacing: 10
                    ChoiceCheck { id: request; checked: true; text: box.label("Request stream over TCP 8000", "TCP 8000 で配信を要求") }
                    RowLayout {
                        Label { text: box.label("Listen on UDP", "UDP 待受ポート") }
                        Item { Layout.fillWidth: true }
                        Stepper {
                            id: port
                            editable: true
                            from: 1024
                            to: 65535
                            value: 8001
                            textFromValue: value => value.toString()
                            valueFromText: text => Number(text)
                        }
                    }
                    GridLayout {
                        enabled: request.checked
                        columns: 2
                        Layout.fillWidth: true
                        Label { text: box.label("Compression", "形式") }
                        DropSelect { dark: box.dark;
                            id: codec
                            Layout.fillWidth: true
                            model: ["JPEG Compat", "JPEG RS · β", "JPEG RS Delta · β"]
                        }
                        Label { text: box.label("Screen", "優先画面") }
                        DropSelect { dark: box.dark;
                            id: priority
                            Layout.fillWidth: true
                            model: box.japanese ? ["上を優先", "下を優先", "上のみ", "下のみ"]
                                                : ["Prefer top", "Prefer bottom", "Top only", "Bottom only"]
                        }
                        Label { text: box.label("JPEG quality", "JPEG 画質") + "   " + Math.round(quality.value) }
                        Slider {
                            id: quality
                            from: 10; to: 100; stepSize: 1; value: 82
                            Layout.fillWidth: true
                            Accessible.name: box.label("JPEG quality", "JPEG 画質")
                            onMoved: box.adjust()
                        }
                        Label { text: box.label("Limit · Mib/s", "帯域上限 · Mib/s") }
                        Stepper { id: bandwidth; from: 4; to: 20; value: 12; onValueModified: box.adjust() }
                    }
                    ChoiceCheck { id: wide; enabled: request.checked; text: box.label("Request 800 px top screen from HR", "HR に上画面 800 px を要求") }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: box.label("Format", "受信形式") + "    "
                            + (["JPEG Compat", "JPEG RS", "JPEG RS Delta"][box.monitor.metrics.mode] || "—")
                            + "\n" + box.label("Top / bottom", "上画面 / 下画面") + "    "
                            + (box.monitor.metrics.mode < 0 ? "—" : box.monitor.metrics.top + " / "
                            + box.monitor.metrics.bottom + " fps    " + box.monitor.metrics.mbps.toFixed(2) + " Mb/s")
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: box.label("Reassembly / decode / texture setup", "再構成 / デコード / テクスチャ準備") + "\n"
                            + box.duration(box.monitor.metrics.assembly) + "   /   " + box.duration(box.monitor.metrics.decode)
                            + "   /   " + box.duration(box.monitor.metrics.upload) + "\n"
                            + box.label("Loss / invalid / queued RS packets", "欠落 / 不正 / RS 待機パケット") + "    "
                            + box.monitor.metrics.losses + "   /   " + box.monitor.metrics.invalid + "   /   " + box.monitor.metrics.depth
                    }
                }
            }
        }
        ScrollView {
            id: picturePane
            visible: tabs.currentIndex === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: parent.width - 14
                spacing: 12
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: box.label("3DS audio", "ゲーム音声"); font.bold: true }
                    Label {
                        visible: box.liveSession
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight
                        text: box.audioStatus
                        color: box.monitor.audio === 3 ? (box.dark ? "#52d7bc" : "#137561") : box.ink
                    }
                }
                DropSelect { dark: box.dark;
                    id: audio
                    objectName: "viewerAudioSource"
                    Layout.fillWidth: true
                    model: [box.label("Off", "なし"), box.label("Wireless · NTR-HR (PCM)", "ワイヤレス · NTR-HR（PCM）")].concat(box.monitor.sources)
                    // ComboBox selects row zero whenever its model is rebuilt,
                    // including on translation or audio device discovery.
                    property int selection: 1
                    function syncSelection(): void { currentIndex = selection }
                    Component.onCompleted: syncSelection()
                    onModelChanged: Qt.callLater(syncSelection)
                    onActivated: index => selection = index
                }
                VButton {
                    objectName: "applyAudioSource"
                    visible: box.liveSession && audio.selection !== box.activeSource
                    enabled: box.monitor.movie !== 1
                    primary: true
                    dark: box.dark
                    text: enabled ? box.label("Reconnect with this source", "再接続して音源を変更")
                                  : box.label("Stop recording to change source", "録画を停止してから変更してください")
                    onClicked: box.reconnectSound()
                }
                RowLayout {
                    enabled: box.liveSession ? box.activeSource > 0 : audio.selection > 0
                    ChoiceCheck {
                        id: playback
                        objectName: "viewerPlayback"
                        text: box.label("Play on PC", "PC で再生")
                        checked: true
                        onToggled: box.applyVolume()
                    }
                    Slider {
                        id: level
                        Layout.fillWidth: true
                        from: 0; to: 100; value: 65; stepSize: 1
                        enabled: playback.checked
                        Accessible.name: box.label("Volume", "音量")
                        onMoved: box.applyVolume()
                    }
                    Label { text: (playback.checked ? Math.round(level.value) : 0) + "%" }
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: box.dark ? "#b1bfd4" : "#51647c"
                    text: audio.selection === 0 ? box.label("No sound in playback or recordings.", "再生と録画の両方で音声を使いません。")
                        : box.muted ? box.label("Playback is muted. Recording still includes audio.", "再生は消音中です。録画には音声が入ります。")
                        : audio.selection === 1 && box.liveSession && box.monitor.audio === 1
                            ? box.label("Check that Dualink loaded NTR-HR 3.6 HR. In the X + Y menu, check Audio Capture. Some games need a line input.",
                                "DualinkでNTR-HR 3.6 HRを読み込んだか、X＋Yメニューの「Audio Capture」がオンか確認してください。ゲームによってはライン入力が必要です。")
                        : audio.selection === 1 ? box.label("For wireless sound, load NTR-HR 3.6 HR from Dualink's Play on PC. You can also connect the headphone jack to a PC line input.",
                            "ワイヤレス音声にはDualinkの「ゲームを映す」でNTR-HR 3.6 HRを読み込みます。3DSのイヤホン端子とPCのライン入力をつなぐ方法もあります。")
                        : box.label("Use a 48 kHz stereo input. Keep the PC speaker volume low to avoid feedback.",
                            "48 kHzのステレオ入力を使用します。ハウリングを防ぐためPCの音量は小さめにしてください。")
                }
                Label { text: box.label("Display & capture", "表示と保存"); font.bold: true }
                DropSelect { dark: box.dark;
                    Layout.fillWidth: true
                    model: box.japanese ? ["ニアレスト", "リニア", "鮮やか · GPU"] : ["Nearest", "Linear", "Vivid · GPU"]
                    currentIndex: box.filterMode
                    onActivated: box.filterMode = currentIndex
                }
                ChoiceCheck {
                    text: box.label("Swap displays", "上下を入替")
                    checked: box.swapped
                    onClicked: box.swapped = checked
                }
                RowLayout {
                    Layout.fillWidth: true
                    VButton {
                        text: box.label("Save to…", "保存先…")
                        dark: box.dark
                        symbol: "folder-open"
                        onClicked: folder.choose(box.directory)
                    }
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: box.directory.toString()
                    }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: tabs.currentIndex === 2
            spacing: 10
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: box.label("Choose a key or pad button. Changes save immediately. Reusing an input swaps its assignment.",
                                 "キーとパッド入力を選ぶと自動保存されます。使用中の入力を選ぶと割り当てが入れ替わります。")
            }
            RowLayout {
                Label { text: "ABXY"; font.bold: true }
                VButton {
                    text: box.label("By position", "位置で合わせる")
                    dark: box.dark
                    onClicked: box.monitor.matchLetters(false)
                }
                VButton {
                    text: box.label("By label", "表記で合わせる")
                    dark: box.dark
                    onClicked: box.monitor.matchLetters(true)
                }
                Item { Layout.fillWidth: true }
                VButton {
                    text: box.label("Reset all", "初期化")
                    dark: box.dark
                    onClicked: box.monitor.resetBindings()
                }
            }
            Label {
                visible: !box.monitor.mappingSaved
                text: box.label("Changes are active, but could not be saved.", "変更を反映しましたが、保存できませんでした。")
                color: box.dark ? "#ff978f" : "#af392f"
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.rightMargin: 16
                Label { Layout.preferredWidth: 82; text: "3DS"; font.bold: true }
                Label { Layout.fillWidth: true; Layout.preferredWidth: 1; text: box.label("Keyboard", "キーボード"); font.bold: true }
                Label { Layout.fillWidth: true; Layout.preferredWidth: 1; text: box.label("Gamepad", "ゲームパッド"); font.bold: true }
            }
            ListView {
                id: controls
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: [0, 1, 10, 11, 8, 9, 14, 15, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 20, 21, 22, 23]
                ScrollBar.vertical: ScrollBar {}
                delegate: RowLayout {
                    id: row
                    required property int modelData
                    readonly property bool extra: row.modelData === 14 || row.modelData === 15 || row.modelData >= 20
                    width: controls.width - 16
                    height: Math.max(45, implicitHeight + 5)
                    Label {
                        Layout.preferredWidth: 82
                        text: box.targetNames[row.modelData] + (row.extra ? " · New" : "")
                        elide: Text.ElideRight
                    }
                    DropSelect { dark: box.dark;
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Accessible.name: box.targetNames[row.modelData] + box.label(" key", " キー")
                        model: box.monitor.keyNames
                        currentIndex: box.monitor.keyMap[row.modelData]
                        onActivated: index => box.monitor.assign(row.modelData, false, index)
                    }
                    DropSelect { dark: box.dark;
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Accessible.name: box.targetNames[row.modelData] + box.label(" gamepad", " パッド")
                        model: box.padNames
                        currentIndex: box.monitor.padMap[row.modelData]
                        onActivated: index => box.monitor.assign(row.modelData, true, index)
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: box.label("Enable InputRedirection in Rosalina on the 3DS. F8 toggles input. Luma does not confirm delivery.",
                                "実機の Rosalina で InputRedirection を有効にし、F8 で入力を切り替えます。実機への到達は確認できません。")
            }
        }
    }
}
