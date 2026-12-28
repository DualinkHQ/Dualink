import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

ScrollView {
    id: home
    signal play()
    signal control()
    signal editNetwork()
    signal manage(bool adding)
    signal select(int index)
    signal configureDevice()
    required property bool viewing
    readonly property bool narrow: width < 780
    contentWidth: availableWidth
    contentHeight: content.implicitHeight+56
    clip: true
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ColumnLayout {
        id: content
        width: Math.min(home.availableWidth-(home.narrow ? 42 : 84), 1010)
        x: (home.availableWidth-width)/2
        y: Math.max(24,(home.height-implicitHeight)/2-12)
        spacing: 19
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: Theme.t("Home","ホーム")
                font.pixelSize: Math.round(27*Theme.scale)
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }
            CmdButton { text: Theme.t("Connection settings","接続設定"); onClicked: home.editNetwork() }
            CmdButton { text: Theme.t("+ Add device","＋ デバイスを追加"); onClicked: home.manage(true) }
        }
        RowLayout {
            visible: Hub.info.selected >= 0
            spacing: 10
            Label { text: Theme.t("Device","使う本体"); color: Theme.dim }
            ComboBox {
                id: deviceList
                objectName: "deviceList"
                Layout.fillWidth: true
                model: Hub.info.deviceNames
                currentIndex: Hub.info.selected
                Accessible.name: Theme.t("Choose a device","デバイスを切り替える")
                onActivated: index => { home.select(index); currentIndex=Qt.binding(() => Hub.info.selected) }
            }
            CmdButton { text: Theme.t("Manage","管理"); onClicked: home.manage(false) }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: home.narrow ? 18 : 30
            Rectangle {
                Layout.preferredWidth: content.width*0.44
                Layout.fillHeight: true
                Layout.minimumHeight: 350
                color: Theme.side; radius: 16
                DeviceView {
                    id: consoleView
                    anchors.fill: parent
                    anchors.margins: 14
                    anchors.bottomMargin: 86
                    monitor: null
                    deviceModel: Theme.model
                    shellColor: Theme.shell
                    innerColor: Theme.inside
                    lidAngle: Theme.angle
                    japanese: Theme.ja
                    demo: false
                    dark: Theme.dark
                    interactive: false
                    yaw: -14
                    pitch: 21
                }
                Column {
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 13
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 3
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: (Theme.detected<0 && !Hub.cfg.deviceMode ? Theme.t("Preview · ","表示例   ") : "") + Theme.models[Theme.model]
                        font.weight: Font.DemiBold
                    }
                    CmdButton {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: Theme.t("Model & color","機種とカラー")
                        quiet: true
                        onClicked: home.configureDevice()
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 13
                Item { Layout.preferredHeight: 3 }
                Label {
                    text: Theme.t("3DS games on your PC","3DS のゲームを PC で遊ぶ")
                    font.weight: Font.DemiBold; font.pixelSize: 22
                }
                Label {
                    Layout.fillWidth: true; wrapMode: Text.Wrap; lineHeight: 1.25
                    color: Theme.dim
                    text: home.viewing ? Theme.t("The viewer is running. Return without reconnecting.","ビューアは動作中です。再接続せずに戻れます。")
                        : Theme.t("Choose Play on PC on the console and start a game. Already running NTR? Connect now.",
                                  "本体で「ゲームを映す」を選んでゲームを起動します。NTR 起動済みなら、そのまま接続できます。")
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: Theme.t("3DS IP","本体 IP"); color: Theme.dim }
                    TextField {
                        id: addr
                        objectName: "homeAddress"
                        Accessible.name: Theme.t("3DS IP address","3DS の IP アドレス")
                        Layout.fillWidth: true
                        Layout.minimumWidth: 120
                        implicitHeight: 40
                        placeholderText: Theme.t("Enter your 3DS IP","3DS の IP を入力")
                        text: Hub.cfg.ip
                        selectByMouse: true
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        onAccepted: launch.clicked()
                        onTextEdited: warning.visible=false
                        onEditingFinished: if (Hub.validAddress(text) && text.trim() !== Hub.cfg.ip) Hub.set("ip",text)
                        background: Rectangle {
                            radius: 7; color: Theme.bg
                            border.color: addr.activeFocus ? Theme.blue : Theme.rule
                            border.width: addr.activeFocus ? 2 : 1
                        }
                    }
                }
                Label {
                    id: warning
                    visible: false
                    color: Theme.alert
                    Layout.fillWidth: true; wrapMode: Text.Wrap
                    text: Theme.t("Use the console’s local IPv4 address, not this PC’s.","PC とは別の、3DS の IP アドレスを入力してください。")
                }
                CmdButton {
                    id: launch
                    objectName: "playOnPc"
                    Layout.fillWidth: true
                    implicitHeight: 44
                    accent: true
                    text: home.viewing ? Theme.t("Return to game","ゲームに戻る") : Theme.t("Play on PC","ゲームを映す")
                    onClicked: {
                        if (!home.viewing && !Hub.validAddress(addr.text)) {
                            warning.visible=true
                            addr.forceActiveFocus()
                            return
                        }
                        if (!home.viewing) Hub.set("ip",addr.text)
                        home.play()
                    }
                }
                Rectangle { Layout.fillWidth: true; Layout.topMargin: 10; Layout.bottomMargin: 10; implicitHeight: 1; color: Theme.rule }
                Label {
                    text: Theme.t("Use the 3DS as a remote","3DS をリモコンにする")
                    font.weight: Font.DemiBold; font.pixelSize: 22
                }
                Label {
                    Layout.fillWidth: true; wrapMode: Text.Wrap; lineHeight: 1.25
                    color: Theme.dim
                    text: Hub.live.active ? Theme.t("Connected. Choose what to share.","接続済みです。画面や操作の共有を選べます。")
                    : Theme.t("Use the touch screen as a trackpad or keyboard. Open Dualink on the console to connect.",
                         "3DS をタッチパッドやキーボードにします。本体の Dualink から接続できます。")
                }
                CmdButton {
                    objectName: "controlPc"
                    Layout.fillWidth: true
                    implicitHeight: 44
                    text: Hub.live.active ? Theme.t("Manage sharing","共有を設定") : Theme.t("Control PC","PC を操作する")
                    onClicked: home.control()
                }
                Item { Layout.preferredHeight: 2 }
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.dim
            font.pixelSize: 12
            text: Theme.t("Use a trusted LAN. Game streaming uses NTR-HR and unencrypted local traffic.",
                "ゲーム配信には NTR-HR を使います。通信は暗号化されないため、信頼できる LAN でご利用ください。")
        }
    }
    Connections {
        target: Hub
        function onChanged(): void { if(!addr.activeFocus && addr.text !== Hub.cfg.ip) addr.text=Hub.cfg.ip }
    }
}
