pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
PageBody {
    id: controller
    heading: Theme.t("Controller","コントローラー")
    subheading: Theme.t("Select a control to change its assignment. Connected inputs light up in blue.",
        "ボタンを選んで割り当てを変更できます。入力したボタンは青く光ります。")
    property int selected: 0
    readonly property var names: ["A","B","Select","Start","→","←","↑","↓","R","L","X","Y","","","ZL","ZR","◉ →","◉ ←","◉ ↑","◉ ↓","C →","C ←","C ↑","C ↓"]
    Option { label: Theme.t("Profile","プロファイル"); key: "profile"; kind: "choice"; choices: [Theme.t("Desktop","デスクトップ"),Theme.t("Game","ゲーム"),Theme.t("Media","メディア")] }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 302
        radius: 14; color: Theme.side
        Rectangle {
            id: body
            anchors.centerIn: parent
            width: 538; height: 225; radius: 30
            color: Theme.bg
            border.color: Theme.rule; border.width: 2
            Rectangle {
                anchors.centerIn: parent
                width: 218; height: 162; color: Theme.side; radius: 6
                border.color: Theme.rule
                Column {
                    anchors.centerIn: parent
                    spacing: 9
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: controller.names[controller.selected]; color: Theme.blue; font.pixelSize: 24; font.bold: true }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: "↓"; color: Theme.dim }
                    Label { anchors.horizontalCenter: parent.horizontalCenter; text: Hub.cfg["key" + controller.selected]; color: Theme.ink; font.pixelSize: 19 }
                }
            }
            Repeater {
                model: [[9,49,-3],[14,113,-6],[15,392,-6],[8,489,-3],
                    [0,493,129],[1,454,167],[10,454,91],[11,415,129],
                    [4,120,160],[5,54,160],[6,103,131],[7,87,193],
                    [16,110,67],[17,44,67],[18,77,36],[19,77,100],
                    [2,402,201],[3,473,201],[20,466,44],[21,400,44],[22,433,16],[23,424,73]]
                delegate: Button {
                    id: part
                    required property var modelData
                    readonly property int key: modelData[0]
                    readonly property bool chosen: key === controller.selected
                    readonly property bool active: (Hub.live.buttons & (1 << key)) !== 0
                    x: modelData[1] - width / 2
                    y: modelData[2] - height / 2
                    width: key === 2 || key === 3 ? 62 : [8,9,14,15].includes(key) ? 48 : key >= 20 ? 26 : 33
                    height: key === 2 || key === 3 ? 24 : key >= 20 ? 26 : 32
                    text: controller.names[key]
                    Accessible.name: text + " · " + Hub.cfg["key" + key]
                    padding: 0
                    contentItem: Text {
                        text: part.text
                        font.pixelSize: part.key >= 16 ? 10 : 13
                        font.weight: Font.DemiBold
                        color: part.active || part.chosen ? "white" : Theme.ink
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: part.active ? Theme.green : part.chosen ? Theme.main : part.hovered ? Theme.tint : Theme.side
                        radius: part.key >= 4 && part.key <= 7 ? 6 : 18
                        border.color: part.visualFocus ? Theme.blue : Theme.rule
                    }
                    onClicked: controller.selected = key
                }
            }
        }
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

