pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer
PageBody {
    id: controller
    heading: Theme.t("Controller","コントローラー")
    subheading: Theme.t("Select a control to change its assignment. Connected inputs light up in blue.",
        "ボタンを選んで割り当てを変更できます。入力したボタンは青く光ります。")
    signal configureDevice()
    property int selected: 0
    readonly property var names: ["A","B","Select","Start","→","←","↑","↓","R","L","X","Y","","","ZL","ZR","◉ →","◉ ←","◉ ↑","◉ ↓","C →","C ←","C ↑","C ↓"]
    Option { label: Theme.t("Profile","プロファイル"); key: "profile"; kind: "choice"; choices: [Theme.t("Desktop","デスクトップ"),Theme.t("Game","ゲーム"),Theme.t("Media","メディア")] }
    readonly property var inputs: Theme.model >= 3 ? [0,1,2,3,4,5,6,7,8,9,10,11,14,15,16,17,18,19,20,21,22,23]
                                                     : [0,1,2,3,4,5,6,7,8,9,10,11,16,17,18,19]
    onInputsChanged: if (!inputs.includes(selected)) selected=0
    RowLayout {
        Label { text: Theme.models[Theme.model]; font.weight: Font.DemiBold }
        Label { Layout.fillWidth: true; text: Theme.t("Drag to rotate","ドラッグで回転"); color: Theme.dim }
        CmdButton { text: Theme.t("Reset view","正面に戻す"); onClicked: { modelView.home(); modelView.yaw=0; modelView.pitch=0 } }
        CmdButton { text: Theme.t("Model & finish","機種とカラー"); onClicked: controller.configureDevice() }
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: Theme.model === 2 ? 352 : 306
        radius: 14; color: Theme.side
        DeviceView {
            id: modelView
            anchors.fill: parent
            anchors.margins: 6
            monitor: null
            deviceModel: Theme.model
            shellColor: Theme.shell
            innerColor: Theme.inside
            lidAngle: 180
            mapping: true
            assignment: controller.names[controller.selected] + "\n" + Hub.cfg["key"+controller.selected]
            interactive: false
            japanese: Theme.ja
            dark: Theme.dark
            demo: false
            held: Hub.live.buttons ?? 0
            selected: controller.selected
            pitch: 8
            yaw: 0
            onPicked: id => controller.selected = id
        }
    }
    Option {
        label: Theme.t("Control","ボタン")
        kind: "choice"
        choices: controller.inputs.map(n => controller.names[n])
        value: controller.inputs.indexOf(controller.selected)
        onEdited: i => controller.selected = controller.inputs[i]
    }
    Option {
        label: controller.names[controller.selected] + Theme.t("  assignment","  の割り当て")
        kind: "choice"; choices: Hub.info.keys
        value: Hub.info.keys.indexOf(Hub.cfg["key"+controller.selected])
        onEdited: i => Hub.set("key"+controller.selected, Hub.info.keys[i])
    }
    Option { label: Theme.t("Trigger","動作"); key: "mode" + controller.selected; kind: "choice"; choices: [Theme.t("Hold","通常"),Theme.t("Long press","長押し"),Theme.t("Toggle","切り替え")] }
    Option { label: Theme.t("Allow PC control","PC 操作を許可"); key: "input" }
    Section { text: Theme.t("Pointer & motion","ポインターとジャイロ") }
    Option { label: Theme.t("Sensitivity","感度"); key: "speed"; kind: "range"; low: 0.1; high: 4; step: 0.1 }
    Option { label: Theme.t("Dead zone","デッドゾーン"); key: "dead"; kind: "range"; low: 0; high: 100 }
    Option { label: Theme.t("Invert vertical","上下を反転"); key: "invert" }
    RowLayout {
        Option { label: Theme.t("Gyro mouse","ジャイロマウス"); key: "gyro" }
        CmdButton { text: Theme.t("Recenter","中心をリセット"); onClicked: Hub.run("center") }
    }
    Section { text: Theme.t("Application rules","アプリごとの設定") }
    Option { label: Theme.t("Only control","操作先を限定"); key: "focus"; kind: "text"; hint: Theme.t("Executable name or blank for any app","実行ファイル名、空欄ですべて") }
    Option { label: Theme.t("Use this profile for","この設定を使うアプリ"); key: "app" + Hub.cfg.profile; kind: "text"; hint: Theme.t("Executable name","実行ファイル名") }
    Option { label: Theme.t("Virtual gamepad","仮想パッド"); key: "virtual" }
    Label {
        visible: Hub.cfg.virtual
        Layout.fillWidth: true; wrapMode: Text.Wrap
        text: Hub.live.pad ? Theme.t("Sending input","出力中") : Theme.t("No output. Requires existing ViGEmBus + system ViGEmClient on Windows, or uinput access on Linux.","出力なし。Windows は導入済みの ViGEmBus とシステムの ViGEmClient、Linux は uinput 権限が必要です。")
        color: Theme.dim
    }
}

