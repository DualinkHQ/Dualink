pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

Item {
    id: home
    signal play()
    signal control()
    signal editNetwork()
    signal manage(bool adding)
    signal select(int index)
    signal configureDevice()
    signal navigate(int index)
    required property bool viewing
    required property int cornerRadius
    readonly property bool compact: height < 635 || width < 920
    readonly property bool registered: Hub.info.selected >= 0
    readonly property int gutter: compact ? 16 : 25
    readonly property real textScale: Math.min(Theme.scale,compact ? 1.12 : 1.3)
    readonly property bool hostWaiting: !!Hub.live.state && Hub.live.state !== "idle" && Hub.live.state !== "error"
    property bool invalid: false

    function focusMenu(page: int): void {
        menu.moveTo(Math.max(0,page-1))
    }

    function startGame(): void {
        if (!viewing) {
            if (!Hub.validAddress(addr.text)) {
                invalid = true
                addr.forceActiveFocus()
                addr.selectAll()
                return
            }
            Hub.set("ip",addr.text)
        }
        play()
    }

    component ActionKey: CmdButton {
        primary: true
        Layout.fillWidth: true
        Layout.preferredHeight: home.compact ? 41 : 52
        font.pixelSize: Math.round((home.compact ? 16 : 18) * home.textScale)
        horizontalPadding: 28
        Glyph {
            anchors.right: parent.right; anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            name: "chevron-right"
            ink: "#ddffffff"
            width: 17; height: 17
        }
    }

    Sky {
        dark: Theme.dark
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: hinge.top

        RowLayout {
            anchors.centerIn: parent
            height: parent.height
            width: Math.min(home.width - 2*home.gutter, 1030)
            spacing: home.compact ? 14 : 34
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: modelKey.height * .55
                    width: Math.min(parent.width, parent.height*1.23)
                    height: width*.21
                    source: "icons/platform.svg"
                    sourceSize: Qt.size(880,200)
                }
                DeviceView {
                    id: consoleView
                    objectName: "homeModel"
                    anchors.fill: parent
                    anchors.bottomMargin: modelKey.height + (home.compact ? 8 : 17)
                    anchors.topMargin: home.compact ? 2 : 9
                    monitor: null
                    deviceModel: Theme.model
                    shellColor: Theme.shell
                    innerColor: Theme.inside
                    lidAngle: Theme.angle
                    demo: false
                    dark: Theme.dark
                    interactive: false
                    initialYaw: -22
                    initialPitch: Theme.model === 2 ? 12 : 30
                    Accessible.role: Accessible.Graphic
                    Accessible.name: Theme.models[Theme.model]
                }
                CmdButton {
                    id: modelKey
                    objectName: "homeAppearance"
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: home.compact ? 7 : 14
                    verticalPadding: home.compact ? 6 : 8
                    font.pixelSize: Math.round(14 * home.textScale)
                    symbol: "palette"
                    text: Theme.models[Theme.model]
                    hint: Theme.t("Model & color","機種とカラー")
                    Accessible.name: text + "  " + hint
                    onClicked: home.configureDevice()
                }
            }

            Sheet {
                dark: Theme.dark
                radius: home.compact ? 20 : 26
                Layout.rightMargin: home.compact ? 8 : 25
                Layout.preferredWidth: Math.min(475,Math.max(380,parent.width*.485))
                Layout.preferredHeight: actions.implicitHeight + (home.compact ? 22 : 42)
                ColumnLayout {
                    id: actions
                    anchors.verticalCenter: parent.verticalCenter
                    x: home.gutter
                    width: parent.width - 2*x
                    spacing: home.compact ? 6 : 11
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 9
                        Image {
                            source: "icons/connect.svg"; sourceSize: Qt.size(96,96)
                            Layout.preferredWidth: home.compact ? 30 : 38
                            Layout.preferredHeight: Layout.preferredWidth
                        }
                        Label {
                            Layout.fillWidth: true
                            text: Theme.t("Quick connect","かんたん接続")
                            color: Theme.ink; font.weight: Font.Bold
                            font.pixelSize: Math.round((home.compact ? 20 : 24)*home.textScale)
                        }
                        CmdButton {
                            objectName: "homeNetwork"
                            text: Theme.t("Network","接続設定")
                            symbol: "sliders-horizontal"
                            font.pixelSize: Math.round(13 * home.textScale)
                            horizontalPadding: 9
                            verticalPadding: 6
                            onClicked: home.editNetwork()
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: home.invalid ? Theme.t("Enter the local IPv4 address of your 3DS, not this PC.","PC とは別の、3DS の IP アドレスを入力してください。")
                            : home.viewing ? Theme.t("Return to the viewer without reconnecting.","再接続せずにビューアへ戻れます。")
                            : Theme.t("Choose “Play on PC” on your 3DS, then start a game.","本体で「ゲームを映す」を選び、ゲームを起動します。")
                        color: home.invalid ? Theme.alert : Theme.dim
                        wrapMode: Text.Wrap
                        font.pixelSize: Math.round((home.compact ? 13 : 14) * home.textScale)
                    }
                    RowLayout {
                        visible: !home.viewing
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: Theme.t("3DS IP","本体 IP")
                            color: Theme.ink
                            font.weight: Font.DemiBold
                            font.pixelSize: Math.round(15 * home.textScale)
                        }
                        RoundedField {
                            id: addr
                            objectName: "homeAddress"
                            dark: Theme.dark
                            Accessible.name: Theme.t("3DS IP address","3DS の IP アドレス")
                            Layout.fillWidth: true
                            implicitHeight: home.compact ? 36 : 42
                            font.pixelSize: Math.round(15 * home.textScale)
                            placeholderText: Theme.t("IP shown on your 3DS","3DS に表示された IP を入力")
                            text: Hub.cfg.ip
                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                            onAccepted: home.startGame()
                            onTextChanged: home.invalid = false
                            onEditingFinished: if (Hub.validAddress(text) && text.trim() !== Hub.cfg.ip) Hub.set("ip",text)
                            invalid: home.invalid
                        }
                    }
                    ActionKey {
                        objectName: "playOnPc"
                        symbol: "play"
                        text: home.viewing ? Theme.t("Return to game","ゲームに戻る") : Theme.t("Play on PC","ゲームを映す")
                        onClicked: home.startGame()
                    }
                    ActionKey {
                        objectName: "controlPc"
                        symbol: "mouse-pointer-2"
                        accent: "#00825d"
                        text: Hub.live.active ? Theme.t("Manage sharing","共有を設定")
                            : home.hostWaiting ? Theme.t("Show connection","接続状況を表示") : Theme.t("Control PC","PC を操作する")
                        hint: Theme.t("Use the 3DS touch screen as a trackpad or keyboard.","3DS の下画面をタッチパッドやキーボードにします。")
                        onClicked: home.control()
                    }
                    Label {
                        Layout.fillWidth: true
                        font.pixelSize: Math.round(12 * home.textScale)
                        wrapMode: Text.Wrap
                        color: Theme.dim
                        text: Theme.t("Game streams are unencrypted. Use a trusted LAN.",
                                      "配信は暗号化されません。信頼できる LAN を使ってください。")
                    }
                }
            }
        }
    }
    Rectangle {
        id: hinge
        width: home.width
        anchors.bottom: grid.top
        height: home.compact ? 28 : 34
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.dark ? "#577394" : "#a6bfcd" }
            GradientStop { position: .1; color: Theme.chromeTop }
            GradientStop { position: .8; color: Theme.chromeBase }
            GradientStop { position: 1; color: Theme.dark ? "#0a182a" : "#b9cad6" }
        }
        Row {
            anchors.centerIn: parent
            spacing: 8
            Image {
                anchors.verticalCenter: parent.verticalCenter
                source: "icons/home.svg"; width: 21; height: 21; sourceSize: Qt.size(63,63)
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: Theme.t("HOME Menu","HOME メニュー")
                color: Theme.ink
                font.pixelSize: 14; font.weight: Font.Bold; font.letterSpacing: .8
            }
        }
        Repeater {
            model: 2
            delegate: Row {
                required property int index
                x: index ? hinge.width - width - 26 : 26
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Repeater {
                    model: 7
                    Rectangle { width: 4; height: 4; radius: 2; color: Theme.dark ? "#637f98" : "#96adbd" }
                }
            }
        }
    }
    Item {
        id: grid
        width: home.width
        anchors.bottom: devicesBar.top
        readonly property int room: home.height - devicesBar.height - hinge.height - actions.implicitHeight
        height: Math.max(112, Math.min(home.compact ? 162 : 255, room - (home.compact ? 38 : 74),
                                       Math.round(home.height * (home.compact ? .27 : .295))))
        Image {
            anchors.fill: parent
            source: "icons/graph.svg"
            fillMode: Image.Tile
            opacity: Theme.dark ? .16 : .84
        }
        MenuStrip {
            id: menu
            anchors.centerIn: parent
            width: Math.min(parent.width - 26,Math.max(724,parent.height*4.65),1100)
            height: parent.height-4
            current: 0
            compact: false
            onNavigate: page => home.navigate(page)
        }
    }
    Rectangle {
        id: devicesBar
        anchors.bottom: parent.bottom
        width: home.width
        height: home.compact ? 55 : 66
        bottomLeftRadius: home.cornerRadius
        bottomRightRadius: home.cornerRadius
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.chromeTop }
            GradientStop { position: 1; color: Theme.chromeBase }
        }
        Rectangle { width: parent.width; height: 1; color: Theme.rule }
        RowLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - home.gutter*2,1100)
            spacing: home.compact ? 8 : 13
            Glyph {
                name: "network"; ink: Theme.dim
                Layout.preferredWidth: 20; Layout.preferredHeight: 20
            }
            Label {
                text: "PC   " + Hub.cfg.local
                color: Theme.dim; font.pixelSize: Math.round(14 * home.textScale); font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Label {
                visible: home.registered && !home.compact
                text: Theme.t("Device","使う本体"); color: Theme.dim
            }
            DropSelect {
                id: deviceList
                visible: home.registered
                dark: Theme.dark
                objectName: "deviceList"
                Layout.preferredWidth: Math.min(305,home.width * .28)
                model: Hub.info.deviceNames
                currentIndex: Hub.info.selected
                Accessible.name: Theme.t("Choose a device","デバイスを切り替える")
                onActivated: index => { home.select(index); currentIndex=Qt.binding(() => Hub.info.selected) }
            }
            CmdButton {
                visible: home.registered
                objectName: "manageDevice"
                text: Theme.t("Manage","管理")
                onClicked: home.manage(false)
            }
            CmdButton {
                objectName: "addDevice"
                symbol: "plus"
                text: Theme.t("Add device","デバイスを追加")
                onClicked: home.manage(true)
            }
        }
    }
    Connections {
        target: Hub
        function onChanged(): void {
            if (!addr.activeFocus && addr.text !== Hub.cfg.ip) {
                addr.text = Hub.cfg.ip
                home.invalid = false
            }
        }
    }
}
