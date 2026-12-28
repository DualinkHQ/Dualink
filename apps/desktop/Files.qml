pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

Item {
    id: page
    signal connectHandheld()
    readonly property bool online: !!Hub.live.active
    readonly property bool shared: !!Hub.cfg.share && !!Hub.info.folderReady
    readonly property bool busy: !!Hub.live.busy
    readonly property bool listing: !!Hub.live.listing
    readonly property bool compact: height < 590 || width < 740
    readonly property bool ready: shared && online
    property string selected: ""
    property bool fromSD: false
    property bool dragging: false
    property bool onTarget: false
    property bool dismissed: false
    readonly property string status: Hub.live.file ?? ""
    readonly property int revision: Hub.live.revision ?? 0
    readonly property var pcFiles: Hub.info.files ?? []
    readonly property var sdFiles: online && shared ? Hub.info.sdNames ?? [] : []
    readonly property bool duplicate: selected !== "" && (fromSD ? pcFiles : sdFiles).some(n => n.toLowerCase()===selected.toLowerCase())
    readonly property bool canCopy: ready && !busy && !listing && !duplicate && !!selected && (fromSD ? sdFiles : pcFiles).includes(selected)
    readonly property string folderPath: Hub.cfg.share ?? ""
    readonly property string activeDevice: Hub.info.deviceName || Hub.live.device || "3DS"
    readonly property string query: search.text.trim().toLowerCase()
    onFolderPathChanged: resetSelection()
    onActiveDeviceChanged: resetSelection()
    onRevisionChanged: { selected=""; dismissed=false }
    onOnlineChanged: resetSelection()
    onVisibleChanged: if (visible && !busy && shared) Hub.run("list")
    onStatusChanged: {
        dismissed=false
        if(status==="OK")selected=""
    }
    function resetSelection(): void {
        selected=""
        dragging=false
        onTarget=false
        search.clear()
    }
    function select(remote: bool, name: string): void {
        if(busy) return
        selected=name
        fromSD=remote
        dismissed=true
    }
    function transfer(): void {
        if(!canCopy)return
        dismissed=false
        Hub.run(fromSD ? "pull" : "push",selected)
    }
    function sizeText(bytes: real): string {
        if(!Number.isFinite(bytes)) return ""
        const index=bytes>=1048576 ? 2 : bytes>=1024 ? 1 : 0
        return (bytes/Math.pow(1024,index)).toFixed(index ? 1 : 0) + [" B"," KiB"," MiB"][index]
    }
    function fileIcon(name: string): string {
        const ext=name.toLowerCase().split(".").pop()
        if(["png","jpg","jpeg","bmp","gif","webp"].includes(ext))return "image"
        if(["zip","7z","rar","gz"].includes(ext))return "file-archive"
        if(["wav","ogg","mp3","flac"].includes(ext))return "file-music"
        if(["mkv","avi","mov","mp4"].includes(ext))return "file-video"
        if(["md","txt","log","csv","json","ini"].includes(ext))return "file-text"
        return "file"
    }
    function resultText(): string {
        switch(status) {
        case "OK": return Theme.t("Transfer complete","転送完了")
        case "Cancelled": return Theme.t("Transfer canceled","転送を中止しました")
        case "Already exists": return Theme.t("File already exists","同名のファイルがあります")
        case "No space": return Theme.t("Not enough space on PC","PC の空き容量が不足しています")
        case "List timeout": return Theme.t("SD not responding. Refresh the list.","SD の応答がありません。一覧を更新してください。")
        case "Peer cancelled": return Theme.t("Check the console and retry.","本体の表示を確認して再試行してください。")
        case "No write permission":
        case "Cannot commit": return Theme.t("Check folder permissions","フォルダの書き込み権限を確認してください")
        default: return Theme.t("Transfer failed. Check the file and retry.","転送に失敗しました。ファイルを確認して再試行してください。")
        }
    }
    PathPicker {
        id: picker
        objectName: "sharePicker"
        dark: Theme.dark
        language: Theme.language
        motion: Motion.enabled
        volumes: Hub.info.drives
        foldersOnly: true
        onPicked: value => Hub.choose("share",value)
    }
    component Tool: Button {
        id: tool
        required property string symbol
        required property string hint
        implicitWidth: 34; implicitHeight: 34
        hoverEnabled: true
        Accessible.name: hint
        opacity: enabled ? 1 : .42
        ToolTip.visible: hovered
        ToolTip.text: hint
        ToolTip.delay: 360
        background: Rectangle {
            color: tool.hovered ? Theme.tint : "transparent"
            border.color: tool.visualFocus ? Theme.blue : "transparent"
            radius: 10
        }
        contentItem: Item {
            Glyph { anchors.centerIn: parent; width: 18; height: 18; name: tool.symbol; ink: tool.hovered ? Theme.blue : Theme.dim }
        }
    }
    component Browser: Rectangle {
        id: pane
        required property bool sd
        readonly property bool available: sd ? page.ready : page.shared
        readonly property bool needsPC: !page.shared
        readonly property var entries: sd ? page.sdFiles : page.pcFiles
        readonly property var names: page.query ? entries.filter(n => n.toLowerCase().includes(page.query)) : entries
        readonly property bool dropHere: page.dragging && sd!==page.fromSD && page.onTarget
        Layout.fillWidth: true; Layout.preferredWidth: 1
        Layout.fillHeight: true
        color: dropHere ? Theme.tint : Theme.paper
        radius: 16
        border.width: dropHere ? 2 : 1
        border.color: dropHere ? Theme.blue : Theme.rule
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 1
            spacing: 0
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: page.compact ? 54 : 68
                gradient: Gradient {
                    GradientStop { position: 0; color: Theme.chromeTop }
                    GradientStop { position: 1; color: Theme.side }
                }
                topLeftRadius: 15; topRightRadius: 15
                RowLayout {
                    anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 10
                    spacing: 10
                    Glyph { name: pane.sd ? "hard-drive" : "monitor"; ink: Theme.ink; Layout.preferredWidth: 22; Layout.preferredHeight: 22 }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: pane.sd ? (page.online ? page.activeDevice : Theme.t("3DS SD card","3DS の SD カード")) : Theme.t("This PC","この PC")
                            font.weight: Font.DemiBold; textFormat: Text.PlainText; elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            font.pixelSize: 12; color: Theme.dim; elide: Text.ElideMiddle
                            textFormat: Text.PlainText
                            text: pane.sd ? "/3ds/Dualink/Files" : page.folderPath || Theme.t("No folder selected","フォルダ未選択")
                            ToolTip.visible: pathHover.hovered && truncated
                            ToolTip.text: text
                            HoverHandler { id: pathHover }
                        }
                    }
                    Tool {
                        visible: !pane.sd && !!page.folderPath
                        symbol: "folder-open"; hint: Theme.t("Change folder","共有フォルダを変更")
                        enabled: !page.busy
                        onClicked: picker.choose(page.folderPath)
                    }
                    Tool {
                        visible: !pane.sd && !!page.folderPath
                        symbol: "x"; hint: Theme.t("Stop folder sharing","フォルダの共有を解除")
                        enabled: !page.busy
                        onClicked: Hub.set("share","")
                    }
                    Label {
                        visible: pane.available; color: Theme.dim; font.pixelSize: 12
                        text: pane.names.length + Theme.t(" files"," 件")
                    }
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.rule }
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                ColumnLayout {
                    id: blank
                    visible: !pane.available || !pane.names.length
                    anchors.centerIn: parent
                    width: Math.min(292,parent.width-30)
                    spacing: page.compact ? 6 : 13
                    readonly property bool connect: pane.sd && !page.online
                    readonly property bool choose: !pane.sd && !page.shared
                    readonly property bool loading: pane.sd && page.listing && page.ready
                    Item {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: page.compact ? 48 : 80
                        implicitHeight: implicitWidth
                        Image {
                            visible: !stateIcon.visible
                            anchors.fill: parent
                            source: pane.sd ? "icons/sd.svg" : "icons/files.svg"
                            sourceSize: Qt.size(160,160)
                        }
                        Glyph {
                            id: stateIcon
                            visible: blank.loading || (!!page.query && pane.available)
                            anchors.centerIn: parent
                            name: blank.loading ? "refresh-cw" : "search"
                            width: 27; height: 27; ink: pane.sd ? Theme.green : Theme.blue
                            RotationAnimator on rotation { from: 0; to: 360; duration: 1200; running: blank.loading && Motion.enabled; loops: Animation.Infinite }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        font.pixelSize: Math.round(16*Theme.scale); font.weight: Font.DemiBold
                        text: blank.choose ? (page.folderPath ? Theme.t("Folder unavailable","フォルダが見つかりません") : Theme.t("PC folder","PC の共有フォルダ"))
                            : blank.connect ? Theme.t("Connect your 3DS","3DS との接続")
                            : pane.needsPC ? Theme.t("Console connected","本体は接続済みです")
                            : blank.loading ? Theme.t("Reading SD card…","SD カードを読み込み中…")
                            : page.query ? Theme.t("No matches","一致するファイルがありません")
                            : Theme.t("No files here","ファイルはありません")
                    }
                    Label {
                        Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap; color: Theme.dim; lineHeight: 1.25; font.pixelSize: 13
                        visible: text.length > 0
                        text: blank.choose ? Theme.t("Only files directly in this folder will be shared with the paired console.","このフォルダ直下のファイルだけを、登録した本体と共有します。")
                            : blank.connect ? Theme.t("Open Dualink on the console and choose Control PC.","本体の Dualink を開き、「PCを操作する」を選びます。")
                            : pane.needsPC ? Theme.t("Choose a PC folder to see the SD list.","PC 側のフォルダを選ぶと一覧が表示されます。")
                            : page.query || blank.loading ? ""
                            : Theme.t("Up to 100 files · 256 MiB each","最大 100 件・1ファイル 256 MiB まで")
                    }
                    CmdButton {
                        visible: blank.choose || blank.connect
                        objectName: pane.sd ? "connectForFiles" : "pickShare"
                        Layout.alignment: Qt.AlignHCenter
                        text: blank.choose ? Theme.t("Select folder","フォルダを選択") : Theme.t("Connect","接続する")
                        symbol: blank.choose ? "folder" : "radio"
                        primary: blank.choose || page.shared
                        onClicked: { if (blank.choose) picker.choose(""); else page.connectHandheld() }
                    }
                }
                ListView {
                    id: list
                    objectName: pane.sd ? "sdFileList" : "localFileList"
                    anchors.fill: parent; anchors.margins: 6; clip: true
                    visible: pane.available && pane.names.length>0
                    boundsBehavior: Flickable.StopAtBounds
                    model: pane.names
                    spacing: 2
                    currentIndex: -1
                    ScrollBar.vertical: ScrollBar {}
                    delegate: ItemDelegate {
                        id: row
                        required property string modelData
                        required property int index
                        width: list.width; height: 44
                        highlighted: page.fromSD===pane.sd && page.selected===modelData
                        enabled: !page.busy
                        Accessible.name: modelData
                        leftPadding: 10; rightPadding: 13
                        background: Rectangle {
                            radius: 10
                            color: row.highlighted ? Theme.tint : row.hovered ? Theme.side : "transparent"
                            border.color: row.visualFocus ? Theme.blue : "transparent"
                        }
                        contentItem: RowLayout {
                            spacing: 10
                            Glyph { name: page.fileIcon(row.modelData); ink: row.highlighted ? Theme.blue : Theme.dim }
                            Label {
                                Layout.fillWidth: true; text: row.modelData; textFormat: Text.PlainText
                                color: row.highlighted ? Theme.blue : Theme.ink
                                elide: Text.ElideMiddle
                                ToolTip.visible: row.hovered && truncated
                                ToolTip.text: text
                            }
                            Label {
                                text: page.sizeText((pane.sd ? Hub.info.sdSizes : Hub.info.fileSizes)?.[row.modelData] ?? 0)
                                font.pixelSize: 12; color: Theme.dim
                            }
                        }
                        onClicked: { list.currentIndex=index; page.select(pane.sd,modelData) }
                        Keys.onReturnPressed: page.select(pane.sd,modelData)
                        DragHandler {
                            id: drag
                            enabled: page.ready && !page.busy && !page.listing
                            target: null
                            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                            xAxis.enabled: true
                            yAxis.enabled: false
                            onActiveChanged: {
                                if(active) {
                                    page.select(pane.sd,row.modelData)
                                    page.dragging=true
                                    page.onTarget=false
                                } else {
                                    if(page.onTarget && page.dragging) page.transfer()
                                    page.dragging=false
                                    page.onTarget=false
                                }
                            }
                            onCanceled: { page.dragging=false;page.onTarget=false }
                            onCentroidChanged: {
                                if(!active) return
                                const targetPane=pane.sd ? pc : sdCard
                                const p=row.mapToItem(targetPane,centroid.position)
                                page.onTarget=targetPane.contains(p) && page.canCopy
                                const point=row.mapToItem(page,centroid.position)
                                floating.x=Math.max(0,Math.min(page.width-floating.width,point.x+8))
                                floating.y=Math.max(0,Math.min(page.height-floating.height,point.y-20))
                            }
                        }
                    }
                }
            }
        }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: page.compact ? 16 : 26
        spacing: page.compact ? 12 : 18
        RowLayout {
            spacing: 9
            PageTitle { icon: "files"; text: Theme.t("File transfer","ファイル転送"); small: page.compact }
            RoundedField {
                id: search
                visible: page.shared
                placeholderText: Theme.t("Filter files","ファイル名で絞り込み")
                Accessible.name: placeholderText
                Layout.preferredWidth: Math.min(235,page.width*.28)
                onTextEdited: page.selected=""
            }
            CmdButton {
                visible: page.shared
                enabled: !page.busy && !page.listing
                symbol: "refresh-cw"; text: Theme.t("Refresh","更新")
                onClicked: Hub.run("list")
            }
        }
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Glyph { name: "shield-check"; ink: Theme.green; Layout.preferredWidth: 17; Layout.preferredHeight: 17 }
            Label {
                Layout.fillWidth: true
                text: Theme.t("Encrypted transfer  ·  Existing files are never overwritten","暗号化して転送  ·  同名のファイルは上書きしません")
                color: Theme.dim; font.pixelSize: 13; wrapMode: Text.Wrap
            }
            Rectangle {
                color: page.online ? Qt.alpha(Theme.green,.12) : Theme.side
                radius: 12; implicitWidth: tag.implicitWidth+22; implicitHeight: 27
                Label { id: tag; anchors.centerIn: parent; text: page.online ? Theme.t("Connected","接続済み") : Theme.t("Disconnected","未接続"); color: page.online ? Theme.green : Theme.dim; font.pixelSize: 12 }
            }
        }
        RowLayout {
            spacing: page.compact ? 12 : 18
            Browser { id: pc; sd: false }
            Browser { id: sdCard; sd: true }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: page.compact && Theme.scale <= 1.15 ? 58 : 70
            radius: 14; color: Theme.side; border.color: Theme.rule
            readonly property bool feedback: !!page.status && !page.dismissed && !page.busy
            id: tray
            RowLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 12
                Glyph {
                    name: tray.feedback ? page.status==="OK" ? "circle-check" : "circle-alert" : page.selected || page.busy ? (page.busy ? Hub.live.toSD : !page.fromSD) ? "arrow-right" : "arrow-left" : "arrow-left-right"
                    ink: tray.feedback ? page.status==="OK" ? Theme.green : Theme.alert : Theme.blue
                }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4
                    Label {
                        Layout.fillWidth: true; elide: Text.ElideMiddle; textFormat: Text.PlainText
                        font.weight: Font.DemiBold
                        text: tray.feedback ? page.resultText() : page.busy ? (Hub.live.fileName ?? "") : page.selected ||
                              (!page.shared ? Theme.t("Send or receive by dragging a file between the two lists","左右の一覧でファイルをドラッグして送受信できます") :
                               !page.online ? Theme.t("Connect your console to transfer files","3DS を接続すると転送できます") :
                               Theme.t("Choose a file or drag it to the other side","ファイルを選ぶか、反対側へドラッグします"))
                    }
                    ProgressBar {
                        Layout.fillWidth: true; visible: page.busy
                        from: 0; to: 100; value: Hub.live.progress ?? 0
                    }
                    Label {
                        visible: !page.busy && text.length>0
                        Layout.fillWidth: true; elide: Text.ElideMiddle; textFormat: Text.PlainText
                        color: page.duplicate ? Theme.alert : Theme.dim; font.pixelSize: 12
                        text: tray.feedback ? Hub.live.fileName ?? "" : page.duplicate ? Theme.t("A file with this name already exists","転送先に同名のファイルがあります")
                            : !page.online && page.selected ? Theme.t("Connect your 3DS first","先に 3DS を接続してください")
                            : page.selected ? (page.fromSD ? "SD  →  PC" : "PC  →  SD")
                            : !page.shared ? Theme.t("Up to 100 files · 256 MiB each","最大 100 件・1 ファイル 256 MiB まで") : ""
                    }
                }
                Label { visible: page.busy; text: (Hub.live.progress ?? 0)+"%"; color: Theme.blue }
                CmdButton {
                    objectName: "copySelection"
                    visible: !!page.selected && !page.busy && page.online
                    text: page.fromSD ? Theme.t("Receive on PC","PC に受信") : Theme.t("Send to SD","SD に送信")
                    primary: page.canCopy; enabled: page.canCopy
                    onClicked: page.transfer()
                }
                CmdButton { visible: page.busy; text: Theme.t("Cancel","中断"); danger: true; onClicked: Hub.run("cancel") }
            }
        }
    }
    Rectangle {
        id: floating
        visible: page.dragging
        z: 10; radius: 9; color: Theme.main; width: Math.min(225,dragText.implicitWidth+22); height: 37
        Label { id: dragText; anchors.fill: parent; anchors.margins: 8; text: page.selected; textFormat: Text.PlainText; elide: Text.ElideMiddle; color: "white" }
    }
}
