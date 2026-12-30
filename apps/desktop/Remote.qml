import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
PageBody {
    id: remotePage
    signal requestStart(bool pair)
    signal editNetwork()
    property bool advanced: false
    property bool revealOptions: false
    onContentHeightChanged: {
        if (revealOptions && advanced) {
            revealOptions = false
            Qt.callLater(function() {
                contentItem.contentY = Math.max(0, Math.min(contentHeight - availableHeight, advancedOptions.y - 60))
            })
        }
    }
    icon: "remote"
    heading: Theme.t("PC remote","PC リモート")
    subheading: Theme.t("Send a 400 × 240 picture to the upper screen. Use the lower screen as a touchpad or keyboard.",
        "上画面には 400 × 240 の映像を送信。下画面はタッチパッドやキーボードとして使えます。")
    GridLayout {
        Layout.fillWidth: true
        columns: remotePage.width >= 760 * Theme.scale ? 2 : 1
        columnSpacing: 28
        rowSpacing: 16
        Pairing {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: parent.columns === 2 ? Math.min(380,remotePage.width*.36) : 1
            Layout.fillWidth: parent.columns === 1
            wide: parent.columns === 2
            onRequestStart: pair => remotePage.requestStart(pair)
            onEditNetwork: remotePage.editNetwork()
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: remotePage.shortPage ? 7 : 12
            Option { key: "source"; kind: "choice"; label: Theme.t("Screen to share","共有する画面"); choices: Hub.info.sources.map(s => Hub.info.review ? s.replace("Display", Theme.t("Display","ディスプレイ")) : s) }
            Label {
                visible: Hub.cfg.source < 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: Theme.alert
                text: Theme.t("Choose a screen or window to resume sharing.","共有を再開する画面またはウィンドウを選んでください。")
            }
            Option {
                visible: Hub.info.screenCount > 1 && Hub.cfg.source >= 0 && Hub.cfg.source < Hub.info.screenCount && !Hub.cfg.region
                key: "switchScreens"
                label: Theme.t("Allow 3DS to switch monitors","3DSからモニター切替を許可")
            }
            Option { key: "video"; enabled: !!Hub.live.active && Hub.cfg.source >= 0; label: Theme.t("Share picture","映像を共有") }
            Option { key: "lowLatency"; label: Theme.t("Low latency","低遅延モード"); objectName: "remoteLowLatency" }
            Label {
                Layout.fillWidth: true
                font.pixelSize: Theme.captionSize
                wrapMode: Text.Wrap
                color: Theme.dim
                text: Hub.cfg.lowLatency
                      ? Theme.t("Up to 60 fps. The PC adapts image quality to keep movement responsive.",
                                "最大60 fps。動きの滑らかさを優先し、PC側で画質を自動調整します。")
                      : Theme.t("Adjust frame rate and quality under More sharing options.",
                                "「共有の詳細設定」でフレームレートと画質を調整できます。")
            }
            Rectangle {
                visible: !!Hub.live.active && !!Hub.live.codec && Hub.cfg.video
                Layout.fillWidth: true
                implicitHeight: rates.implicitHeight + 20
                radius: 12
                color: Theme.side
                Label {
                    id: rates
                    objectName: "remoteRates"
                    anchors.verticalCenter: parent.verticalCenter
                    x: 14
                    width: parent.width - 28
                    color: Theme.ink
                    wrapMode: Text.Wrap
                    text: (Hub.live.codec === 2 ? "H.264" : "JPEG")
                        + "    " + Theme.t("Sent ", "送信 ") + (Hub.live.fps || 0) + " fps"
                        + "    " + Theme.t("Decoded ", "3DS 復号 ") + (Hub.live.decodedFps || 0) + " fps"
                        + "    " + Theme.t("Frame round trip ", "映像の往復 ") + (Hub.live.frameRtt >= 0 ? Hub.live.frameRtt + " ms" : "—")
                }
            }
            Option { key: "input"; label: Theme.t("Allow PC control","PC 操作を許可") }
            Option { key: "audio"; label: Theme.t("Share system audio","音声を共有"); enabled: Hub.cfg.video }
            Label {
                objectName: "remoteAudioStatus"
                font.pixelSize: Theme.captionSize
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: Hub.cfg.audio && Hub.live.audioSignal ? (Theme.dark ? "#54d8ba" : "#147961") : Theme.dim
                text: !Hub.cfg.video ? Theme.t("Turn on Share picture to send PC audio to the 3DS.", "PCの音を3DSに送るには「映像を共有」をオンにします。")
                    : !Hub.cfg.audio ? Theme.t("Shares all sound on the selected output.", "選んだ再生デバイスの音がすべて3DSに送られます。")
                    : !Hub.live.active ? Theme.t("Audio starts when the 3DS connects.", "3DSの接続後に音声共有が始まります。")
                    : !(Hub.live.flags & 4) ? Theme.t("The 3DS could not start its DSP audio service.", "3DSで音声機能（DSP）を開始できません。")
                    : !Hub.live.codec ? Theme.t("On the 3DS, switch from controller mode to PC remote.", "3DS側を操作専用からPCリモートに切り替えてください。")
                    : !Hub.live.audio ? Theme.t("Cannot capture audio. Check the playback device below.", "音声を取得できません。下の再生デバイスを確認してください。")
                    : Hub.cfg.volume === 0 ? Theme.t("Volume is set to zero.", "送信音量が0です。")
                    : Hub.live.audioSignal ? Theme.t("Sending audio. Check the 3DS volume and mute setting.", "音声を送信中です。3DSの音量と消音設定を確認してください。")
                    : Theme.t("Waiting for sound. Choose the output playing your audio.", "音声を待っています。PCで音が出ている再生デバイスを選んでください。")
            }
            ColumnLayout {
                visible: Hub.cfg.video && Hub.cfg.audio
                Layout.fillWidth: true
                spacing: 10
                Option { key: "output"; kind: "choice"; label: Theme.t("Playback device","再生デバイス"); choices: Hub.info.outputs.map(s => (s === "Default" || s === "Default output") ? Theme.t("Default","既定") : s) }
                Option { key: "volume"; label: Theme.t("Send volume","送信音量"); kind: "range"; suffix: " %" }
            }
        }
    }
    Section { text: Theme.t("View on 3DS","3DSでの見え方") }
    RowLayout {
        Layout.fillWidth: true
        CmdButton {
            text: Theme.t("Fit","全体表示")
            primary: !Hub.cfg.fillScreen && Hub.cfg.zoom === 1
            symbol: "shrink"
            onClicked: Hub.adjustView(0)
        }
        CmdButton {
            text: Theme.t("Fill","画面いっぱい")
            primary: Hub.cfg.fillScreen
            symbol: "expand"
            onClicked: Hub.adjustView(1)
        }
        Item { Layout.fillWidth: true }
        Repeater {
            model: [1.5,2,3,4]
            CmdButton {
                required property real modelData
                text: modelData + "×"
                primary: Hub.cfg.zoom === modelData
                onClicked: { Hub.set("zoom",modelData); Hub.set("follow",true) }
            }
        }
    }
    Option { key: "zoom"; label: Theme.t("Zoom","拡大率"); kind: "range"; low: 1; high: 8; step: 0.1; suffix: " ×" }
    Option { key: "follow"; label: Theme.t("Follow cursor","カーソルを追う"); visible: Hub.cfg.zoom > 1 || Hub.cfg.fillScreen }
    Option { key: "panX"; label: Theme.t("Horizontal pan","左右位置"); kind: "range"; visible: (Hub.cfg.zoom > 1 || Hub.cfg.fillScreen) && !Hub.cfg.follow }
    Option { key: "panY"; label: Theme.t("Vertical pan","上下位置"); kind: "range"; visible: (Hub.cfg.zoom > 1 || Hub.cfg.fillScreen) && !Hub.cfg.follow }
    Option { key: "speed"; label: Theme.t("Sensitivity","感度"); kind: "range"; low: 0.1; high: 4; step: 0.1; suffix: " ×" }
    CmdButton {
        objectName: "moreSharingOptions"
        symbol: remotePage.advanced ? "chevron-up" : "chevron-down"
        text: remotePage.advanced ? Theme.t("Hide advanced settings","詳細設定を閉じる") : Theme.t("More sharing options","共有の詳細設定")
        onClicked: {
            remotePage.revealOptions = !remotePage.advanced
            remotePage.advanced = !remotePage.advanced
        }
    }
    ColumnLayout {
        Layout.fillWidth: true
        id: advancedOptions
        visible: remotePage.advanced
        spacing: 10
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: Theme.t("Switching displays shares the selected screen. Refreshing the list pauses sharing.",
                          "共有中に画面を選ぶとすぐに切り替わります。画面一覧の更新時には共有を一時停止します。")
            color: Theme.dim
        }
        Section { text: Theme.t("Capture","キャプチャ") }
        RowLayout {
            Option { key: "windows"; label: Theme.t("Include windows","ウィンドウも選択") }
            CmdButton { text: Theme.t("Refresh","更新"); onClicked: Hub.refresh() }
        }
        Option { key: "region"; label: Theme.t("Crop to region","範囲を指定") }
        GridLayout {
            visible: Hub.cfg.region
            columns: 4
            Repeater {
                model: ["left","top","cw","ch"]
                delegate: RoundedField { dark: Theme.dark;
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    validator: IntValidator { bottom: 0; top: 32768 }
                    text: Hub.cfg[modelData]
                    Accessible.name: ["X","Y",Theme.t("Width","幅"),Theme.t("Height","高さ")][index]
                    onEditingFinished: Hub.set(modelData,Number(text))
                    ToolTip.text: Accessible.name
                    ToolTip.visible: activeFocus
                }
            }
        }
        Option { key: "cursor"; label: Theme.t("Pointer marker","ポインター表示") }
        Label {
            visible: !!Hub.info.captureError
            text: Theme.t("Cannot capture. Check the selected source and screen recording permission.","映像を取得できません。選択した画面と画面収録の権限を確認してください。")
            color: Theme.alert; wrapMode: Text.Wrap; Layout.fillWidth: true
        }
        Section { text: Theme.t("Stream quality","配信品質") }
        Option { key: "avc"; label: Theme.t("Try H.264 on New","New で H.264 を試す") }
        Option { visible: !Hub.cfg.lowLatency; key: "auto"; label: Theme.t("Adaptive quality","画質を自動調整") }
        Option { visible: !Hub.cfg.lowLatency; key: "quality"; label: Theme.t("Quality limit","画質上限"); kind: "range"; low: 20; high: 90 }
        Option { visible: !Hub.cfg.lowLatency; key: "fps"; label: Theme.t("Frame rate limit","フレームレート上限"); kind: "range"; low: 1; high: 60; suffix: " fps" }
    }
}
