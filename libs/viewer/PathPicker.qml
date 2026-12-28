pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore
import Qt.labs.folderlistmodel

Popup {
    id: picker

    property bool dark: false
    property bool japanese: false
    property bool motion: true
    property bool foldersOnly: false
    property var volumes: []
    signal picked(url value)

    readonly property color ink: dark ? "#f3f5fa" : "#162132"
    readonly property color muted: dark ? "#a6afc2" : "#5e697a"
    readonly property color rule: dark ? "#363e4d" : "#e1e6ed"
    readonly property color side: dark ? "#191e27" : "#f4f6f9"
    readonly property color hover: dark ? "#2d3748" : "#edf1f7"
    readonly property color tint: dark ? "#233960" : "#e4ecff"
    readonly property color blue: dark ? "#90b7ff" : "#245bdb"
    readonly property bool windows: Qt.platform.os === "windows"
    readonly property string homePath: local(StandardPaths.writableLocation(StandardPaths.HomeLocation))
    readonly property var places: [
        { name: t("Home","ホーム"), icon: "house", path: homePath },
        { name: t("Desktop","デスクトップ"), icon: "folder", path: local(StandardPaths.writableLocation(StandardPaths.DesktopLocation)) },
        { name: t("Documents","ドキュメント"), icon: "folder", path: local(StandardPaths.writableLocation(StandardPaths.DocumentsLocation)) },
        { name: t("Downloads","ダウンロード"), icon: "folder", path: local(StandardPaths.writableLocation(StandardPaths.DownloadLocation)) },
        { name: t("Videos","ビデオ"), icon: "folder", path: local(StandardPaths.writableLocation(StandardPaths.MoviesLocation)) }
    ]
    readonly property var drives: {
        const list = []
        if (volumes) {
            for (let i = 0; i < volumes.length; ++i) list.push(clean(volumes[i]))
        }
        if (!list.length) {
            list.push(windows ? homePath.slice(0,3) : "/")
            if (windows && location && !list.includes(location.slice(0,3))) list.push(location.slice(0,3))
        }
        return list
    }
    property string location: ""
    property string selection: ""
    property bool selectionIsFolder: false
    property string pendingFile: ""
    property string warning: ""
    property var history: []
    property bool editing: false
    property bool loading: false
    property FolderListModel files: null
    readonly property bool ready: !loading && !!files && files.status === FolderListModel.Ready && !!location
    readonly property bool canConfirm: editing ? !!address.text.trim() : ready && (foldersOnly || !!selection)

    function t(en: string, ja: string): string { return japanese ? ja : en }
    function local(value: url): string {
        let source = value.toString()
        if (/^file:\/\/\//i.test(source)) source = source.slice(7)
        else if (/^file:/i.test(source) && !/^file:\/\//i.test(source)) source = source.slice(5)
        try { source = decodeURIComponent(source) } catch (error) { return "" }
        if (windows && /^\/[A-Za-z]:/.test(source)) source = source.slice(1)
        return clean(source)
    }
    function clean(input: string): string {
        let path = windows ? input.replace(/\\/g, "/") : input
        const drive = windows && /^[A-Za-z]:(\/|$)/.test(path)
        if (!drive && (windows || !path.startsWith("/") || path.startsWith("//"))) return ""
        const start = drive ? path.charAt(0).toUpperCase() + ":/" : "/"
        const parts = (drive ? path.slice(2) : path).split("/")
        const normalized = []
        for (let i = 0; i < parts.length; ++i) {
            if (!parts[i] || parts[i] === ".") continue
            if (parts[i] === "..") normalized.pop()
            else normalized.push(parts[i])
        }
        return start + normalized.join("/")
    }
    function fileUrl(path: string, forListing: bool): url {
        // Qt 6.8 FolderListModel parses the decoded local path as a URL again.
        // Escape reserved characters for that extra pass only when listing.
        let value = forListing ? path.replace(/%/g,"%25").replace(/#/g,"%23").replace(/\?/g,"%3F") : path
        value = encodeURI(value).replace(/#/g,"%23").replace(/\?/g,"%3F")
        return Qt.resolvedUrl((windows ? "file:///" : "file://") + value)
    }
    function directory(path: string): bool {
        if (!path) return false
        const candidate = fileUrl(path,true)
        // rootFolder accepts existing directories only. A separate model
        // validates typed paths without losing the active directory on error.
        probe.rootFolder = "qrc:/"
        probe.rootFolder = candidate
        const actual = local(probe.rootFolder)
        return !!actual && same(actual,local(candidate))
    }
    function above(path: string): string {
        const rootLength = windows ? 3 : 1
        return path.length <= rootLength ? "" : path.slice(0,Math.max(rootLength,path.lastIndexOf("/")))
    }
    function display(path: string): string { return windows ? path.replace(/\//g,"\\") : path }
    function same(a: string, b: string): bool { return windows ? a.toLowerCase() === b.toLowerCase() : a === b }
    function choose(initial: url): void {
        history = []
        location = ""
        if (!navigate(local(initial) || homePath, false)) navigate(homePath, false)
        open()
    }
    function clearSelection(): void {
        selection = ""
        selectionIsFolder = false
        rows.currentIndex = -1
    }
    function go(input: string): bool { return navigate(input,true) }
    function releaseList(): void {
        const previous = files
        files = null
        if (previous) previous.destroy()
    }
    function navigate(input: string, remember: bool): bool {
        let path = clean(input)
        let target = ""
        if (!directory(path)) {
            const parentPath = above(path)
            if (foldersOnly || !directory(parentPath)) {
                warning = t("Folder not found or unavailable.", "フォルダが見つからないか、開けません。")
                return false
            }
            target = path
            path = parentPath
        }
        if (remember && location && !same(location,path)) history = history.concat([location]).slice(-32)
        clearSelection()
        location = path
        pendingFile = target
        warning = ""
        editing = false
        address.text = display(path)
        address.cursorPosition = address.length
        // A fresh model keeps delayed results from the previous folder out
        // of the new selection. Closing the popup releases its watcher.
        loading = true
        releaseList()
        files = listing.createObject(picker, { folder: fileUrl(path,true), showFiles: !foldersOnly }) as FolderListModel
        if (files && files.status === FolderListModel.Ready) resolveSelection()
        return true
    }
    function resolveSelection(): void {
        if (!location || !files || files.status !== FolderListModel.Ready) return
        loading = false
        clearSelection()
        rows.positionViewAtBeginning()
        if (pendingFile) {
            const index = files.indexOf(fileUrl(pendingFile,false))
            if (index >= 0) selectRow(index)
            else warning = t("File not found or unavailable.", "ファイルが見つからないか、開けません。")
            pendingFile = ""
        }
    }
    function back(): void {
        if (!history.length) return
        const previous = history[history.length-1]
        history = history.slice(0,-1)
        navigate(previous, false)
    }
    function up(): void { if (above(location)) go(above(location)) }
    function visitAddress(): void {
        let text = address.text.trim()
        if (/^file:/i.test(text)) text = local(Qt.resolvedUrl(text))
        if (text === "~" || text.startsWith("~/")) text = homePath + text.slice(1)
        if (go(text)) rows.forceActiveFocus(Qt.TabFocusReason)
        else address.forceActiveFocus()
    }
    function selectRow(index: int): void {
        if (!ready || index < 0 || index >= files.count) return
        selection = clean(files.get(index,"filePath"))
        selectionIsFolder = files.isFolder(index)
        editing = false
        warning = ""
        address.text = display(location)
        rows.currentIndex = index
        rows.positionViewAtIndex(index,ListView.Contain)
    }
    function activate(): void {
        if (selection && selectionIsFolder) go(selection)
        else confirm()
    }
    function confirm(): void {
        if (editing) { visitAddress(); return }
        if (!canConfirm) return
        if (!foldersOnly && selectionIsFolder) { go(selection); return }
        const result = selection || location
        if (foldersOnly ? !directory(result) : files.indexOf(fileUrl(result,false)) < 0) {
            warning = t("That item is no longer available.", "この項目は利用できなくなりました。")
            clearSelection()
            return
        }
        picked(fileUrl(result,false))
        close()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(710, (parent ? parent.width : 750) - 40)
    height: Math.min(522, (parent ? parent.height : 562) - 40)
    modal: true
    popupType: Popup.Item
    focus: true
    padding: 20
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: rows.forceActiveFocus(Qt.OtherFocusReason)
    onClosed: {
        releaseList()
        location = ""
        pendingFile = ""
    }
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: picker.dark ? "#76000000" : "#45101b32" }
    background: Rectangle {
        radius: 14
        color: picker.dark ? "#1c2029" : "#ffffff"
        border.color: picker.rule
    }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: picker.motion ? 120 : 0 }
        NumberAnimation { property: "scale"; from: 0.98; to: 1; duration: picker.motion ? 145 : 0; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: picker.motion ? 90 : 0 }
    }
    FolderListModel {
        id: probe
        folder: "qrc:/"
        showDirs: false
        showFiles: false
    }
    Component {
        id: listing
        FolderListModel {
            id: contents
            showDirsFirst: true
            showOnlyReadable: true
            sortCaseSensitive: false
            onStatusChanged: {
                if (contents === picker.files && status === FolderListModel.Ready && picker.loading)
                    picker.resolveSelection()
            }
        }
    }
    Shortcut {
        sequence: "Ctrl+L"
        enabled: picker.opened
        onActivated: { address.forceActiveFocus(); address.selectAll() }
    }
    Shortcut {
        sequence: "Alt+Left"
        enabled: picker.opened
        onActivated: picker.back()
    }
    Shortcut {
        sequence: "Alt+Up"
        enabled: picker.opened
        onActivated: picker.up()
    }

    component Tool: Button {
        id: tool
        required property string symbol
        required property string hint
        Accessible.name: hint
        implicitWidth: 34
        implicitHeight: 34
        hoverEnabled: true
        padding: 7
        opacity: enabled ? 1 : 0.36
        contentItem: Glyph { name: tool.symbol; ink: picker.ink }
        background: Rectangle {
            radius: 9
            color: tool.down || tool.hovered ? picker.hover : "transparent"
            border.width: tool.visualFocus ? 2 : 0
            border.color: picker.blue
        }
    }
    component Place: Button {
        id: shortcut
        required property string symbol
        required property string path
        readonly property bool current: picker.same(picker.location, path)
        width: parent ? parent.width : 144
        implicitHeight: 36
        padding: 9
        hoverEnabled: true
        contentItem: RowLayout {
            spacing: 9
            Glyph {
                name: shortcut.symbol
                ink: shortcut.current ? picker.blue : picker.muted
                Layout.preferredWidth: 17
                Layout.preferredHeight: 17
            }
            Label {
                Layout.fillWidth: true
                text: shortcut.text
                textFormat: Text.PlainText
                font.pixelSize: 13
                elide: Text.ElideRight
                color: shortcut.current ? picker.blue : picker.ink
            }
        }
        background: Rectangle {
            radius: 8
            color: shortcut.current ? picker.tint : shortcut.hovered ? picker.hover : "transparent"
            border.width: shortcut.visualFocus ? 2 : 0
            border.color: picker.blue
        }
        onClicked: picker.go(path)
    }

    contentItem: ColumnLayout {
        spacing: 13
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Glyph { name: picker.foldersOnly ? "folder-open" : "file"; ink: picker.blue }
            Label {
                Layout.fillWidth: true
                text: picker.foldersOnly ? picker.t("Choose folder","フォルダを選択") : picker.t("Choose file","ファイルを選択")
                font.pixelSize: 19
                font.weight: Font.DemiBold
                color: picker.ink
            }
            Tool { symbol: "x"; hint: picker.t("Close","閉じる"); onClicked: picker.close() }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 5
            Tool {
                objectName: "pathBack"
                symbol: "chevron-left"
                hint: picker.t("Back","戻る")
                enabled: picker.history.length > 0
                onClicked: picker.back()
            }
            Tool {
                objectName: "pathUp"
                symbol: "arrow-up"
                hint: picker.t("Parent folder","上の階層")
                enabled: !!picker.above(picker.location)
                onClicked: picker.up()
            }
            RoundedField {
                id: address
                objectName: "pathAddress"
                Layout.fillWidth: true
                Layout.minimumWidth: 110
                dark: picker.dark
                invalid: !!picker.warning && picker.editing
                font.pixelSize: 13
                Accessible.name: picker.t("Path","パス")
                placeholderText: picker.t("Enter a path","パスを入力")
                onTextEdited: {
                    picker.editing = true
                    picker.warning = ""
                    picker.clearSelection()
                }
                onAccepted: picker.visitAddress()
            }
            Tool {
                objectName: "pathGo"
                symbol: picker.editing ? "chevron-right" : "refresh-cw"
                hint: picker.editing ? picker.t("Go","移動") : picker.t("Refresh","更新")
                onClicked: picker.visitAddress()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: 162
                visible: picker.width >= 560
                radius: 11
                color: picker.side
                Flickable {
                    anchors.fill: parent
                    anchors.margins: 8
                    clip: true
                    contentWidth: width
                    contentHeight: shortcuts.height
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }
                    Column {
                        id: shortcuts
                        width: parent.width
                        spacing: 2
                        Repeater {
                            model: picker.places
                            delegate: Place {
                                required property var modelData
                                symbol: modelData.icon
                                path: modelData.path
                                text: modelData.name
                                visible: !!path
                            }
                        }
                        Label {
                            width: parent.width
                            leftPadding: 9
                            topPadding: 12
                            bottomPadding: 6
                            color: picker.muted
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            text: picker.t("Drives","ドライブ")
                        }
                        Repeater {
                            model: picker.drives
                            delegate: Place {
                                required property string modelData
                                symbol: "hard-drive"
                                path: modelData
                                text: picker.display(path)
                            }
                        }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 120
                radius: 11
                color: "transparent"
                border.color: picker.rule
                ListView {
                    id: rows
                    objectName: "pathRows"
                    anchors.fill: parent
                    anchors.margins: 6
                    clip: true
                    visible: picker.ready
                    model: picker.files
                    boundsBehavior: Flickable.StopAtBounds
                    currentIndex: -1
                    keyNavigationEnabled: false
                    activeFocusOnTab: true
                    highlightMoveDuration: 0
                    ScrollBar.vertical: ScrollBar { id: scroll }
                    Keys.onDownPressed: picker.selectRow(Math.min(count-1,currentIndex+1))
                    Keys.onUpPressed: picker.selectRow(Math.max(0,currentIndex-1))
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Backspace) {
                            picker.up()
                            event.accepted = true
                        }
                    }
                    Keys.onReturnPressed: picker.activate()
                    Keys.onEnterPressed: picker.activate()
                    Keys.onSpacePressed: picker.confirm()
                    delegate: ItemDelegate {
                        id: entry
                        required property int index
                        required property string fileName
                        required property string filePath
                        required property bool fileIsDir
                        readonly property bool chosen: picker.same(picker.selection, picker.clean(filePath))
                        width: rows.width - (scroll.visible ? scroll.width : 0)
                        height: 38
                        hoverEnabled: true
                        padding: 10
                        focusPolicy: Qt.NoFocus
                        Accessible.name: fileName
                        background: Rectangle {
                            radius: 8
                            color: entry.chosen ? picker.tint : entry.hovered ? picker.hover : "transparent"
                            border.width: entry.chosen && rows.activeFocus ? 1 : 0
                            border.color: picker.blue
                        }
                        contentItem: RowLayout {
                            spacing: 10
                            Glyph {
                                name: entry.fileIsDir ? "folder" : "file"
                                ink: entry.fileIsDir ? picker.blue : picker.muted
                                Layout.preferredWidth: 18
                                Layout.preferredHeight: 18
                            }
                            Label {
                                text: entry.fileName
                                textFormat: Text.PlainText
                                Layout.fillWidth: true
                                elide: Text.ElideMiddle
                                color: entry.chosen ? picker.blue : picker.ink
                                font.pixelSize: 14
                            }
                            Glyph {
                                visible: entry.fileIsDir || entry.chosen
                                name: entry.fileIsDir ? "chevron-right" : "check"
                                ink: entry.chosen ? picker.blue : picker.muted
                                Layout.preferredWidth: 15
                                Layout.preferredHeight: 15
                            }
                        }
                        onClicked: {
                            rows.forceActiveFocus(Qt.MouseFocusReason)
                            picker.selectRow(index)
                        }
                        onDoubleClicked: {
                            picker.selectRow(index)
                            picker.activate()
                        }
                    }
                }
                Label {
                    anchors.centerIn: parent
                    width: parent.width-28
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    visible: !picker.files || !picker.ready || picker.files.count === 0
                    color: picker.muted
                    text: !picker.ready ? picker.t("Loading…","読み込み中…")
                        : picker.foldersOnly ? picker.t("No subfolders","サブフォルダはありません")
                        : picker.t("This folder is empty","フォルダは空です")
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 9
            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                textFormat: Text.PlainText
                font.pixelSize: 13
                color: picker.warning ? (picker.dark ? "#ff978f" : "#af392f") : picker.muted
                elide: Text.ElideMiddle
                text: picker.warning || (picker.selection ? picker.display(picker.selection)
                      : picker.foldersOnly ? picker.t("Current folder","現在のフォルダ")
                      : picker.t("Select a file","ファイルを選んでください"))
            }
            VButton {
                dark: picker.dark
                text: picker.t("Cancel","キャンセル")
                onClicked: picker.close()
            }
            VButton {
                objectName: "pathAccept"
                primary: true
                dark: picker.dark
                enabled: picker.canConfirm
                Layout.minimumWidth: 92
                text: picker.editing ? picker.t("Go","移動")
                    : picker.foldersOnly ? picker.t("Choose folder","選択") : picker.t("Open","開く")
                onClicked: picker.confirm()
            }
        }
    }
}
