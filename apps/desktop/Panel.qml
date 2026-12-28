pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

PageBody {
    id: panel
    icon: "panel"
    heading: Theme.t("Action panel", "操作パネル")
    subheading: Theme.t("Select a button to edit it. Tap it on the 3DS Panel tab to run its action.",
                        "ここでボタンを選んで編集し、3DS の「パネル」でタップして実行します。")

    signal focusSlot(int targetSlot)
    property int selected: 0
    property int draft: -1
    property string warning
    readonly property bool compact: width < 800 || height < 610
    readonly property int fieldHeight: Math.max(compact ? 36 : 42, Math.round(30 * Theme.scale))
    readonly property int small: Math.round((compact ? 12 : 13) * Theme.scale)
    readonly property var icons: ["","music","diamond","play","arrow-right","star"]
    readonly property var iconLabels: [Theme.t("None","なし"), Theme.t("Music","音楽"), Theme.t("Diamond","ひし形"), Theme.t("Play","再生"), Theme.t("Right arrow","右矢印"), Theme.t("Star","星")]
    readonly property var actions: [Theme.t("Media control","メディア操作"), Theme.t("Keyboard shortcut","キーボード操作"), Theme.t("Type text","定型文を入力"), Theme.t("Open application","アプリを開く"), Theme.t("Switch profile","プロファイル切替")]
    readonly property var media: ["Play","Prev","Next","Vol-","Vol+","Mute"]
    readonly property var mediaIcons: ["play","skip-back","skip-forward","volume-1","volume-2","volume-x"]
    readonly property var mediaLabels: [Theme.t("Play / pause","再生 / 一時停止"), Theme.t("Previous track","前の曲"), Theme.t("Next track","次の曲"), Theme.t("Volume down","音量を下げる"), Theme.t("Volume up","音量を上げる"), Theme.t("Toggle mute","ミュート切替")]
    readonly property var profiles: [Theme.t("Desktop","デスクトップ"), Theme.t("Game","ゲーム"), Theme.t("Media","メディア")]
    readonly property var defaultTitles: [
        Theme.t("Play","再生"), Theme.t("Next","次の曲"), Theme.t("Mute","消音"),
        Theme.t("Vol-","音量−"), Theme.t("Vol+","音量+"), Theme.t("Prev","前の曲"),
        Theme.t("Copy","コピー"), Theme.t("Paste","貼り付け"), Theme.t("Undo","元に戻す"),
        profiles[0], profiles[1], profiles[2]
    ]
    function applyTitles(): void { Hub.setDefaultLabels(defaultTitles) }
    onDefaultTitlesChanged: Qt.callLater(applyTitles)
    readonly property string valueKey: "value" + selected
    readonly property string saved: String(Hub.cfg[valueKey] ?? "")
    readonly property int storedAction: actionFor(selected)
    readonly property int action: draft < 0 ? storedAction : draft
    readonly property string value: draft < 0 ? saved : ""
    readonly property string example: Qt.platform.os === "osx" ? "Cmd + C" : "Ctrl + C"

    function actionFor(slot: int): int {
        const kind = Number(Hub.cfg["kind" + slot])
        if (kind === 0) return media.includes(Hub.cfg["value" + slot]) ? 0 : 1
        return kind + 1
    }
    function summary(slot: int): string {
        const v = String(Hub.cfg["value" + slot] ?? "")
        if (!v) return Theme.t("Unassigned", "未設定")
        switch (actionFor(slot)) {
        case 0: return mediaLabels[media.indexOf(v)]
        case 1: {
            const keys = v.split(",").join(" + ")
            const common = ({ "Ctrl,C":Theme.t("Copy","コピー"), "Ctrl,V":Theme.t("Paste","貼り付け"), "Ctrl,Z":Theme.t("Undo","元に戻す") })
            if (Theme.language !== 1 && common[v]) return compact ? common[v] : common[v] + "   " + v.replace(",","+")
            return keys
        }
        case 2: return actions[2]
        case 3: return v.replace(/^.*[\\/]/, "")
        default: return profiles[Number(v)-1] ?? Theme.t("Unassigned","未設定")
        }
    }
    function shortcut(text: string): string {
        const input = text.trim()
        // Existing profiles can contain a literal Vol+ key.
        const parts = input.includes(",") ? input.split(",") : input.split(/\s*\+\s*(?=[a-z0-9])/i)
        const codes = Hub.info.keys.filter(k => k !== "-")
        if (Qt.platform.os === "osx") codes.push("Cmd")
        const list = []
        for (let i = 0; i < parts.length; ++i) {
            const token = parts[i].trim().toLowerCase()
            const match = codes.find(k => k.toLowerCase() === token)
            if (!match || list.includes(match)) return ""
            list.push(match)
        }
        return list.join(",")
    }
    function chooseSlot(slot: int): void {
        selected = slot
        draft = -1
        warning = ""
    }
    function move(by: int): void {
        const next = selected + by
        if (next < 0 || next >= 12) return
        Hub.swapSlots(selected, next)
        chooseSlot(next)
    }
    function commit(v: string): void {
        if (draft >= 0 && !v) return
        const kind = Math.max(0,action-1)
        if (kind !== Hub.cfg["kind"+selected]) {
            // Never reinterpret the old payload as an app path or a shortcut.
            Hub.set(valueKey,"")
            Hub.set("kind"+selected,kind)
        }
        Hub.set(valueKey,v)
        draft = -1
        warning = ""
    }

    component Caption: Label {
        color: Theme.dim
        font.pixelSize: panel.small
        font.weight: Font.Medium
    }
    component Hint: ToolTip {
        id: tip
        delay: 500
        timeout: 2400
        horizontalPadding: 11
        verticalPadding: 7
        margins: 8
        width: Math.min(240,implicitWidth)
        contentItem: Text {
            text: tip.text
            textFormat: Text.PlainText
            font.pixelSize: panel.small
            color: Theme.ink
            elide: Text.ElideMiddle
        }
        background: Rectangle { color: Theme.bg; border.color: Theme.rule; radius: 9 }
    }
    component MoveButton: Button {
        id: shift
        required property int by
        readonly property string title: by < 0 ? Theme.t("Move earlier", "前に移動") : Theme.t("Move later", "後ろに移動")
        enabled: panel.selected + by >= 0 && panel.selected + by < 12
        implicitHeight: panel.compact ? 30 : 34
        implicitWidth: implicitHeight
        padding: 7
        opacity: enabled ? 1 : 0.38
        hoverEnabled: true
        Accessible.name: title
        Hint { visible: shift.hovered; text: shift.title }
        contentItem: Glyph { name: shift.by < 0 ? "arrow-left" : "arrow-right"; ink: Theme.ink }
        background: KeySurface {
            dark: Theme.dark; hot: shift.hovered; pressed: shift.down; focused: shift.visualFocus
        }
        onClicked: panel.move(by)
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: panel.compact ? 16 : 26

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.minimumWidth: 0
            spacing: panel.compact ? 12 : 21
            Repeater {
                model: 2
                delegate: ColumnLayout {
                    id: page
                    required property int index
                    Layout.fillWidth: true
                    spacing: panel.compact ? 5 : 8
                    Label {
                        Layout.preferredHeight: panel.compact ? 30 : 34
                        verticalAlignment: Text.AlignVCenter
                        color: Theme.ink
                        font.weight: Font.DemiBold
                        font.pixelSize: Math.round(16 * Theme.scale)
                        text: Theme.t("Page ", "ページ ") + (page.index + 1)
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: panel.compact ? 6 : 9
                        rowSpacing: columnSpacing
                        Repeater {
                            model: 6
                            delegate: Button {
                                id: tile
                                required property int index
                                readonly property int slot: index + page.index * 6
                                readonly property string title: String(Hub.cfg["label"+slot] ?? "").slice(0,14)
                                readonly property int iconIndex: Number(Hub.cfg["icon"+slot])
                                readonly property bool mediaIcon: iconIndex === 1 && panel.actionFor(slot) === 0
                                readonly property string symbol: mediaIcon
                                    ? panel.mediaIcons[panel.media.indexOf(Hub.cfg["value"+slot])]
                                    : panel.icons[iconIndex] || ""
                                readonly property int symbolSize: panel.compact ? 16 : 18
                                readonly property int gap: panel.compact ? 5 : 7
                                readonly property string detail: panel.summary(slot)
                                readonly property bool chosen: panel.selected === slot
                                objectName: "panelSlot" + slot
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                Layout.preferredWidth: 1
                                Layout.preferredHeight: Math.max(panel.compact ? 59 : 68, 48 * Theme.scale)
                                padding: 5
                                hoverEnabled: true
                                Accessible.name: (title || Theme.t("Button ", "ボタン ") + (slot+1)) + ", " + detail
                                Hint {
                                    visible: tile.hovered && !tile.chosen
                                    text: tile.title ? tile.title + "  ·  " + tile.detail : tile.detail
                                }
                                background: KeySurface {
                                    dark: Theme.dark
                                    primary: tile.chosen
                                    accent: Theme.dark ? "#7444be" : "#7441c2"
                                    hot: tile.hovered
                                    pressed: tile.down
                                    focused: tile.visualFocus
                                }
                                contentItem: ColumnLayout {
                                    spacing: 3
                                    Item { Layout.fillHeight: true }
                                    Row {
                                        Layout.alignment: Qt.AlignHCenter
                                        spacing: tile.gap
                                        Glyph {
                                            visible: !!tile.symbol
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: tile.symbolSize
                                            height: width
                                            name: tile.symbol
                                            ink: tile.chosen ? "white" : Theme.blue
                                        }
                                        Label {
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: Math.max(0,Math.min(implicitWidth,
                                                tile.availableWidth - (tile.symbol ? tile.symbolSize + tile.gap : 0)))
                                            text: tile.title || Theme.t("No label","ラベルなし")
                                            textFormat: Text.PlainText
                                            elide: Text.ElideRight
                                            color: tile.chosen ? "white" : Theme.ink
                                            font.weight: Font.DemiBold
                                            font.pixelSize: Math.round((panel.compact ? 13 : 14) * Theme.scale)
                                        }
                                    }
                                    Label {
                                        visible: !tile.symbol || tile.mediaIcon
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        text: tile.detail
                                        textFormat: Text.PlainText
                                        elide: Text.ElideMiddle
                                        horizontalAlignment: Text.AlignHCenter
                                        font.pixelSize: Math.round((panel.compact ? 11 : 12) * Theme.scale)
                                        color: tile.chosen ? "#e3edff" : Theme.dim
                                    }
                                    Item { Layout.fillHeight: true }
                                }
                                Keys.onPressed: event => {
                                    const by = event.key === Qt.Key_Left ? -1 : event.key === Qt.Key_Right ? 1
                                        : event.key === Qt.Key_Up ? -3 : event.key === Qt.Key_Down ? 3 : 0
                                    if (!by || tile.slot+by < 0 || tile.slot+by >= 12) return
                                    panel.chooseSlot(tile.slot+by)
                                    panel.focusSlot(tile.slot+by)
                                    event.accepted = true
                                }
                                Connections {
                                    target: panel
                                    function onFocusSlot(targetSlot: int): void {
                                        if (tile.slot === targetSlot) tile.forceActiveFocus(Qt.TabFocusReason)
                                    }
                                }
                                onClicked: panel.chooseSlot(slot)
                            }
                        }
                    }
                }
            }
        }

        Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; color: Theme.rule }

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.minimumWidth: 0
            spacing: panel.compact ? 8 : 15
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Label {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    elide: Text.ElideRight
                    color: Theme.ink
                    font.weight: Font.DemiBold
                    font.pixelSize: Math.round(16 * Theme.scale)
                    text: Theme.t("Button ", "ボタン ") + (panel.selected + 1)
                }
                Caption { text: Theme.t("Move", "移動") }
                MoveButton { by: -1; objectName: "panelEarlier" }
                MoveButton { by: 1; objectName: "panelLater" }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: panel.compact ? 3 : 5
                RowLayout {
                    Layout.fillWidth: true
                    Caption { Layout.fillWidth: true; text: Theme.t("Label on 3DS", "3DS の表示名") }
                    Caption { text: nameField.length + " / 14" }
                }
                RoundedField {
                    id: nameField
                    objectName: "panelLabel"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: panel.fieldHeight
                    dark: Theme.dark
                    maximumLength: 14
                    Accessible.name: Theme.t("Label on 3DS","3DS の表示名")
                    text: Hub.cfg["label" + panel.selected] ?? ""
                    placeholderText: Theme.t("Enter a label", "表示名を入力")
                    onEditingFinished: {
                        const k = "label"+panel.selected
                        if (text !== Hub.cfg[k]) Hub.set(k,text)
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: panel.compact ? 3 : 5
                Caption { text: Theme.t("Icon","アイコン") }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: panel.compact ? 5 : 7
                    Repeater {
                        model: panel.icons
                        delegate: Button {
                            id: icon
                            required property int index
                            required property string modelData
                            readonly property bool chosen: Number(Hub.cfg["icon"+panel.selected]) === index
                            objectName: "panelIcon" + index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            Layout.preferredHeight: panel.fieldHeight
                            hoverEnabled: true
                            padding: panel.compact ? 9 : 11
                            Accessible.name: panel.iconLabels[index]
                            Hint { visible: icon.hovered; text: panel.iconLabels[icon.index] }
                            contentItem: Glyph {
                                name: icon.modelData || "x"
                                ink: icon.chosen ? Theme.blue : Theme.dim
                            }
                            background: KeySurface {
                                dark: Theme.dark; hot: icon.hovered || icon.chosen
                                pressed: icon.down || icon.chosen; focused: icon.visualFocus || icon.chosen
                            }
                            onClicked: Hub.set("icon"+panel.selected,index)
                        }
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: panel.compact ? 3 : 5
                Caption { text: Theme.t("Action","操作の種類") }
                DropSelect {
                    objectName: "panelAction"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: panel.fieldHeight
                    dark: Theme.dark
                    Accessible.name: Theme.t("Action","操作の種類")
                    model: panel.actions
                    currentIndex: panel.action
                    onActivated: index => {
                        panel.draft = index === panel.storedAction ? -1 : index
                        panel.warning = ""
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: panel.compact ? 3 : 5
                Caption {
                    id: assignmentLabel
                    text: [Theme.t("Media key","メディアキー"),Theme.t("Key combination","キーの組み合わせ"),
                           Theme.t("Text to type","入力する定型文"),Theme.t("Application","アプリ"),
                           Theme.t("Profile","プロファイル")][panel.action] ?? ""
                }
                DropSelect {
                    objectName: "panelValueChoice"
                    visible: panel.action === 0 || panel.action === 4
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: panel.fieldHeight
                    dark: Theme.dark
                    Accessible.name: assignmentLabel.text
                    model: panel.action === 0 ? panel.mediaLabels : panel.profiles
                    currentIndex: panel.action === 0 ? panel.media.indexOf(panel.value) : [ "1","2","3" ].indexOf(panel.value)
                    displayText: currentIndex < 0 ? Theme.t("Choose…","選択してください") : currentText
                    onActivated: index => panel.commit(panel.action === 0 ? panel.media[index] : String(index+1))
                }
                RoundedField {
                    id: content
                    objectName: "panelText"
                    visible: panel.action === 1 || panel.action === 2
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.preferredHeight: panel.fieldHeight
                    dark: Theme.dark
                    maximumLength: 512
                    text: panel.action === 1 ? panel.value.replace(/,/g," + ") : panel.action === 2 ? panel.value : ""
                    placeholderText: panel.action === 1 ? panel.example : Theme.t("Thank you!", "お疲れさまです。")
                    Accessible.name: assignmentLabel.text
                    invalid: visible && panel.action === 1 && !!text.trim() && !panel.shortcut(text)
                    onTextEdited: panel.warning = ""
                    onEditingFinished: {
                        if (!visible || invalid) return
                        const next = panel.action === 1 ? panel.shortcut(text) : text
                        if (next !== panel.value) panel.commit(next)
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: panel.action === 3
                    spacing: 6
                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        font.pixelSize: panel.small
                        text: panel.value || Theme.t("No app selected", "未選択")
                        textFormat: Text.PlainText
                        color: panel.value ? Theme.ink : Theme.dim
                        elide: Text.ElideMiddle
                    }
                    CmdButton {
                        objectName: "panelChooseApp"
                        symbol: "folder-open"
                        text: Theme.t("Browse","選択")
                        Layout.preferredHeight: panel.fieldHeight
                        onClicked: chooser.choose(panel.value)
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                wrapMode: Text.Wrap
                color: panel.warning || content.invalid ? Theme.alert : Theme.dim
                font.pixelSize: panel.small
                text: {
                    if (panel.warning) return panel.warning
                    if (content.invalid) return Theme.t("Check the keys. Try ","キーを確認してください。例  ") + panel.example
                    if (panel.action === 1) return Theme.t("Example  ","入力例  ") + panel.example + "    /    Alt + Tab"
                    if (panel.draft >= 0) return Theme.t("Set a value to replace the current action.", "内容を指定すると今の操作が置き換わります。")
                    return Hub.cfg.input ? Theme.t("Changes save automatically.", "変更は自動で保存されます。")
                                         : Theme.t("To use the panel, enable PC control in Controller.", "使うには「コントローラー」で PC 操作を許可します。")
                }
            }
        }
    }

    PathPicker {
        id: chooser
        objectName: "appPicker"
        dark: Theme.dark
        language: Theme.language
        motion: Motion.enabled
        volumes: Hub.info.drives
        foldersOnly: false
        onPicked: value => {
            const path = chooser.local(value)
            const key = panel.valueKey
            Hub.choose(key,value)
            if (!path || !chooser.same(Hub.cfg[key], path)) {
                panel.warning = Theme.t("Choose an executable application.", "実行可能なアプリを選んでください。")
                return
            }
            Hub.set("kind"+panel.selected,2)
            panel.draft = -1
            panel.warning = ""
        }
    }
}
