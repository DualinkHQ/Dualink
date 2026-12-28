pragma ComponentBehavior: Bound
import QtQuick
import Dualink.Viewer
import QtQuick.Layouts

PageBody {
    id: panel
    heading: Theme.t("Action panel","操作パネル")
    subheading: Theme.t("Edit twelve shortcuts across two pages. Only registered actions can run from the handheld.",
        "2 ページに 12 個の操作を登録できます。3DS から実行できるのは PC で設定した操作だけです。")
    property int selected: 0
    readonly property int page: Math.floor(selected / 6)
    readonly property var icons: ["","music","diamond","play","arrow-right","star"]
    readonly property var iconLabels: Theme.ja ? ["なし","音楽","ひし形","再生","右矢印","星"] : ["None","Music","Diamond","Play","Right arrow","Star"]
    RowLayout {
        Repeater {
            model: 2
            delegate: CmdButton {
                required property int index
                text: Theme.t("Page ","ページ ") + (index + 1)
                accent: panel.page === index
                onClicked: panel.selected = index * 6
            }
        }
    }
    GridLayout {
        columns: 3
        columnSpacing: 12
        rowSpacing: 12
        Layout.fillWidth: true
        Repeater {
            model: 6
            delegate: CmdButton {
                required property int index
                readonly property int slot: index + panel.page * 6
                Layout.fillWidth: true
                Layout.preferredHeight: 83
                Layout.preferredWidth: 1
                symbol: panel.icons[Hub.cfg["icon"+slot]]
                text: Hub.cfg["label"+slot]
                accent: panel.selected === slot
                onClicked: panel.selected = slot
            }
        }
    }
    Section { text: Theme.t("Edit button ","ボタンを編集  ") + (panel.selected+1) }
    Option { label: Theme.t("Label","ラベル"); kind: "text"; key: "label"+panel.selected }
    Option { label: Theme.t("Icon","アイコン"); kind: "choice"; key: "icon"+panel.selected; choices: panel.iconLabels }
    Option { label: Theme.t("Action","操作"); kind: "choice"; key: "kind"+panel.selected; choices: [Theme.t("Keys / media","キー・メディア"),Theme.t("Type text","テキスト入力"),Theme.t("Open application","アプリ起動"),Theme.t("Change profile","プロファイル変更")] }
    RowLayout {
        Option {
            label: Theme.t("Value","内容"); kind: "text"; key: "value"+panel.selected
            hint: ["Ctrl,C  /  Play  /  Vol+","Text","Application","1 – 3"][Hub.cfg["kind"+panel.selected]]
        }
        CmdButton { visible: Hub.cfg["kind"+panel.selected] === 2; text: Theme.t("Select","選択"); symbol: "folder-open"; onClicked: chooser.choose("") }
    }
    PathPicker {
        id: chooser
        objectName: "appPicker"
        dark: Theme.dark
        japanese: Theme.ja
        motion: Motion.enabled
        volumes: Hub.info.drives
        foldersOnly: false
        onPicked: value => Hub.choose("value"+panel.selected,value)
    }
    RowLayout {
        CmdButton { text: Theme.t("Move left","前に移動"); enabled: panel.selected>0; onClicked: { Hub.swapSlots(panel.selected,panel.selected-1); --panel.selected } }
        CmdButton { text: Theme.t("Move right","次に移動"); enabled: panel.selected<11; onClicked: { Hub.swapSlots(panel.selected,panel.selected+1); ++panel.selected } }
    }
}

