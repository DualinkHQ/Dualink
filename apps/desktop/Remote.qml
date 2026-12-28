import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
PageBody {
    id: remotePage
    signal requestStart(bool pair)
    signal editNetwork()
    property bool advanced: false
    heading: Theme.t("PC remote","PC リモート")
    subheading: Theme.t("Send a 400 × 240 picture to the upper screen. Use the lower screen as a touchpad or keyboard.",
        "上画面には 400 × 240 の映像を送信。下画面はタッチパッドやキーボードとして使えます。")
    Pairing { onRequestStart: pair => remotePage.requestStart(pair); onEditNetwork: remotePage.editNetwork() }
    Option { key: "source"; kind: "choice"; label: Theme.t("Screen to share","共有する画面"); choices: Hub.info.sources }
    Option { key: "video"; label: Theme.t("Share picture","映像を共有") }
    Option { key: "input"; label: Theme.t("Allow PC control","PC 操作を許可") }
    Option { key: "audio"; label: Theme.t("Share system audio","音声を共有"); enabled: Hub.cfg.video }
    CmdButton {
        text: remotePage.advanced ? Theme.t("Hide advanced settings","詳細設定を閉じる") : Theme.t("More sharing options","共有の詳細設定")
        onClicked: remotePage.advanced=!remotePage.advanced
    }
    ColumnLayout {
    Layout.fillWidth: true
    visible: remotePage.advanced
    spacing: 10
    Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        text: Theme.t("Selecting a different source stops sharing. Turn it on again after you check the source.",
                      "映像ソースを変更すると共有が止まります。選択先を確認してから再度オンにしてください。")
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
                Accessible.name: ["X","Y","Width","Height"][index]
                onEditingFinished: Hub.set(modelData,Number(text))
                ToolTip.text: Accessible.name
                ToolTip.visible: activeFocus
            }
        }
    }
    Option { key: "zoom"; label: Theme.t("Zoom","拡大率"); kind: "range"; low: 1; high: 8; step: 0.1; suffix: " ×" }
    Option { key: "follow"; label: Theme.t("Follow cursor","カーソルを追う"); visible: Hub.cfg.zoom > 1 }
    Option { key: "panX"; label: Theme.t("Horizontal pan","左右位置"); kind: "range"; visible: Hub.cfg.zoom > 1 && !Hub.cfg.follow }
    Option { key: "panY"; label: Theme.t("Vertical pan","上下位置"); kind: "range"; visible: Hub.cfg.zoom > 1 && !Hub.cfg.follow }
    Option { key: "cursor"; label: Theme.t("Pointer marker","ポインター表示") }
    Label {
        visible: !!Hub.info.captureError
        text: Theme.t("Cannot capture. Check the selected source and screen recording permission.","映像を取得できません。選択した画面と画面収録の権限を確認してください。")
        color: Theme.alert; wrapMode: Text.Wrap; Layout.fillWidth: true
    }
    Section { text: Theme.t("Stream quality","配信品質") }
    Option { key: "avc"; label: Theme.t("Try H.264 on New","New で H.264 を試す") }
    Option { key: "auto"; label: Theme.t("Adaptive quality","画質を自動調整") }
    Option { key: "quality"; label: Theme.t("Quality limit","画質上限"); kind: "range"; low: 20; high: 90 }
    Option { key: "fps"; label: Theme.t("Frame rate limit","フレームレート上限"); kind: "range"; low: 1; high: 30; suffix: " fps" }
    Section { text: Theme.t("System audio","システム音声") }
    Option { key: "output"; kind: "choice"; label: Theme.t("Playback device","再生デバイス"); choices: Hub.info.outputs }
    Option { key: "volume"; label: Theme.t("Volume","音量"); kind: "range"; suffix: " %" }
    }
}
