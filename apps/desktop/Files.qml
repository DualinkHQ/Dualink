pragma ComponentBehavior: Bound
import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts

PageBody {
    heading: Theme.t("Files","ファイル")
    subheading: Theme.t("Share one folder with the paired device. Transfers use SHA-256 and never overwrite existing files.",
        "ペアリング済み端末と 1 フォルダだけを共有します。SHA-256 で内容を検証し、同名ファイルは上書きしません。")
    PathPicker {
        id: folder
        objectName: "sharePicker"
        dark: Theme.dark
        japanese: Theme.ja
        motion: Motion.enabled
        volumes: Hub.info.drives
        foldersOnly: true
        onPicked: value => Hub.choose("share",value)
    }
    RowLayout {
        CmdButton { text: Theme.t("Select folder","共有先を選択"); accent: true; symbol: "folder-open"; onClicked: folder.choose(Hub.cfg.share) }
        Label { Layout.fillWidth: true; textFormat: Text.PlainText; text: Hub.cfg.share || Theme.t("Sharing off","共有オフ"); elide: Text.ElideMiddle; color: Theme.dim }
        CmdButton { visible: !!Hub.cfg.share; text: Theme.t("Unshare","共有を解除"); onClicked: Hub.set("share","") }
    }
    Label { text: Theme.t("Changing the folder disconnects the current session.","共有先を変更すると現在の接続を終了します。"); color: Theme.dim }
    RowLayout {
        Layout.fillWidth: true
        spacing: 18
        Repeater {
            model: 2
            delegate: ColumnLayout {
                id: list
                required property int index
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Label { text: list.index ? "SD  /  Dualink / Files" : "PC"; font.bold: true }
                ListView {
                    id: names
                    Layout.fillWidth: true
                    Layout.preferredHeight: 240
                    clip: true
                    model: list.index ? Hub.live.remote ?? [] : Hub.info.files
                    ScrollBar.vertical: ScrollBar {}
                    delegate: ItemDelegate {
                        id: item
                        required property string modelData
                        required property int index
                        width: names.width
                        highlighted: ListView.isCurrentItem
                        contentItem: Label { text: item.modelData; textFormat: Text.PlainText; elide: Text.ElideMiddle }
                        onClicked: names.currentIndex = index
                    }
                }
                CmdButton {
                    enabled: !!Hub.live.active && !Hub.live.busy && !!names.currentItem && !!Hub.cfg.share
                    text: list.index ? Theme.t("Receive on PC","PC に受信") : Theme.t("Send to SD","SD に送信")
                    onClicked: Hub.run(list.index ? "pull" : "push",names.model[names.currentIndex])
                }
            }
        }
    }
    ProgressBar { visible: !!Hub.live.busy; Layout.fillWidth: true; value: (Hub.live.progress ?? 0)/100 }
    RowLayout {
        CmdButton { text: Theme.t("Refresh","一覧更新"); onClicked: Hub.run("list") }
        Label { text: Hub.live.file ?? ""; textFormat: Text.PlainText; color: Theme.dim; Layout.fillWidth: true; elide: Text.ElideMiddle }
        CmdButton { visible: !!Hub.live.busy; text: Theme.t("Cancel","中断"); onClicked: Hub.run("cancel") }
    }
}

