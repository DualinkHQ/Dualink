import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore

Popup {
    id: box
    required property GameMonitor monitor
    required property bool japanese
    required property bool dark
    required property bool modern
    property string peer
    property string localIp
    property url directory: monitor.defaultFolder
    property int filterMode: 1
    property bool swapped: false
    readonly property color ink: dark ? "#eef2fa" : "#162132"

    function configuration(): var {
        return {
            peer: box.peer, local: box.localIp, modern: box.modern, port: port.value,
            request: request.checked, mode: codec.currentIndex, quality: Math.round(quality.value),
            mbps: bandwidth.value, priority: priority.currentIndex, wide: wide.checked, automatic: autoTune.checked,
            source: audio.currentIndex, monitor: playback.checked, swapAB: face.checked
        }
    }
    function label(en: string, ja: string): string { return japanese ? ja : en }
    function duration(x: real): string { return x < 0 ? "—" : x.toFixed(2) + " ms" }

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
        property alias face: face.checked
        property alias automatic: autoTune.checked
        property alias wide: wide.checked
        property alias request: request.checked
    }

    FolderDialog {
        id: folder
        currentFolder: box.directory
        onAccepted: box.directory = selectedFolder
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
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: parent.width - 14
                spacing: 11

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: box.label("3DS", "3DS") + "  " + (box.peer || "—") + "     PC  " + (box.localIp || "—")
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: box.label("Changes to the stream, audio source and buttons apply on reconnect.",
                                    "配信、音源、ボタンの変更は次の接続から有効です。")
                }
                CheckBox { id: request; checked: true; text: box.label("Request stream over TCP 8000", "TCP 8000 で配信を要求") }
                RowLayout {
                    Label { text: box.label("Listen on UDP", "UDP 待受ポート") }
                    Item { Layout.fillWidth: true }
                    SpinBox {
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
                    ComboBox {
                        id: codec
                        Layout.fillWidth: true
                        model: ["JPEG Compat", "JPEG RS · β", "JPEG RS Delta · β"]
                    }
                    Label { text: box.label("Screen", "優先画面") }
                    ComboBox {
                        id: priority
                        Layout.fillWidth: true
                        model: box.japanese ? ["上を優先", "下を優先", "上のみ", "下のみ"]
                                            : ["Prefer top", "Prefer bottom", "Top only", "Bottom only"]
                    }
                    Label { text: box.label("Quality", "画質") + "   " + Math.round(quality.value) }
                    Slider { id: quality; from: 10; to: 100; stepSize: 1; value: 72; Layout.fillWidth: true }
                    Label { text: box.label("Limit · Mib/s", "帯域上限 · Mib/s") }
                    SpinBox { id: bandwidth; from: 4; to: 20; value: 12 }
                }
                CheckBox { id: autoTune; enabled: request.checked; text: box.label("Adapt quality to network load", "通信状況に合わせて画質を自動調整") }
                CheckBox { id: wide; enabled: request.checked; text: box.label("Request 800 px top screen from HR", "HR に上画面 800 px を要求") }
                Label { text: box.label("Audio source", "音源"); font.bold: true }
                ComboBox {
                    id: audio
                    Layout.fillWidth: true
                    model: [box.label("Off", "なし"), "NTR-HR · PCM"].concat(box.monitor.sources)
                    currentIndex: 1
                }
                RowLayout {
                    CheckBox { id: playback; text: box.label("Monitor", "再生"); checked: true }
                    Slider {
                        Layout.fillWidth: true
                        from: 0; to: 100; value: 65
                        Accessible.name: box.label("Volume", "音量")
                        onMoved: box.monitor.setVolume(Math.round(value))
                    }
                }
                Label { text: "Luma InputRedirection"; font.bold: true }
                CheckBox { id: face; text: box.label("Match gamepad letters instead of positions", "ゲームパッドの表記に合わせる") }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: box.label("Arrow keys · D-pad     X Z S A · A B X Y     Q E · L R\nEnter · START     Backspace · SELECT     IJKL · Circle Pad\nNew models only     TFGH · C-stick     1 3 · ZL ZR\nEsc releases controls. Delivery cannot be confirmed.",
                                    "矢印 · 十字     X Z S A · A B X Y     Q E · L R\nEnter · START     Backspace · SELECT     IJKL · スライドパッド\nNew のみ     TFGH · C スティック     1 3 · ZL ZR\nEsc で入力解除。実機への到達は確認できません。")
                }
                Label { text: box.label("Display & capture", "表示と保存"); font.bold: true }
                ComboBox {
                    Layout.fillWidth: true
                    model: box.japanese ? ["ニアレスト", "リニア", "鮮やか · GPU"] : ["Nearest", "Linear", "Vivid · GPU"]
                    currentIndex: box.filterMode
                    onActivated: box.filterMode = currentIndex
                }
                CheckBox {
                    text: box.label("Swap displays", "上下を入替")
                    checked: box.swapped
                    onClicked: box.swapped = checked
                }
                RowLayout {
                    Layout.fillWidth: true
                    VButton {
                        text: box.label("Save to…", "保存先…")
                        dark: box.dark
                        onClicked: folder.open()
                    }
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: box.directory.toString()
                    }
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
}
