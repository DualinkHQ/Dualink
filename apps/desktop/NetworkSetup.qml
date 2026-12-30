import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
Popup {
    popupType: Popup.Item
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: "#7608101c" }
    enter: Reveal {}
    exit: Dismiss {}
    id: net
    property bool hostActive: false
    property bool viewing: false
    property bool invalid: false
    modal: true
    focus: true
    width: Math.min(530,parent.width-32)
    height: Math.min(parent.height-30,layout.implicitHeight+48)
    padding: 23
    background: Sheet { dark: Theme.dark }
    onOpened: {
        net.invalid=false
        peer.text=Hub.cfg.ip
        const suggested=Hub.refreshNetworks()
        adapter.currentIndex=Hub.info.ips.indexOf(suggested)
        modelChoice.currentIndex=Hub.cfg.model
    }
    function previewMenu(): void {
        if (!Hub.info.review) return
        adapter.model = ["Ethernet   192.0.2.1","vEthernet (Default Switch)   192.0.2.22","Wi-Fi   192.0.2.34","Loopback   127.0.0.1"]
        adapter.currentIndex = 0
        adapter.popup.open()
    }
    function dismissMenu(): void { adapter.popup.close() }
    function save(): void {
        if (peer.text.trim()!=="" && !Hub.validAddress(peer.text)) { invalid=true; peer.forceActiveFocus(); return }
        if (adapter.currentIndex>=0 && Hub.info.ips[adapter.currentIndex]!==Hub.cfg.local)
            Hub.set("local",Hub.info.ips[adapter.currentIndex])
        Hub.set("ip",peer.text)
        Hub.set("model",modelChoice.currentIndex)
        close()
    }
    ScrollView {
        id: scroll
        anchors.fill: parent; clip: true
        contentWidth: availableWidth
        ColumnLayout {
            id: layout
            width: scroll.availableWidth-10
            spacing: 13
            PageTitle { icon: "connect"; small: true; text: Theme.t("Connection settings","接続設定") }
            Label { text: Theme.t("3DS IP address","3DS の IP アドレス"); font.bold: true }
            RoundedField { dark: Theme.dark;
                id: peer
                objectName: "consoleAddress"
                Layout.fillWidth: true
                placeholderText: Theme.t("Enter the IP shown on the 3DS","3DS に表示された IP を入力")
                selectByMouse: true
                invalid: net.invalid
                onAccepted: net.save()
                onTextEdited: net.invalid=false
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                color: net.invalid ? Theme.alert : Theme.dim
                text: net.invalid ? Theme.t("Enter a valid local address for the console.","3DS の LAN 内の IP を入力してください。") :
                     Theme.t("The address is filled in after pairing. You can also enter it manually.","ペアリング済みなら自動入力されます。IP が変わったらここで変更できます。")
            }
            DropSelect { dark: Theme.dark;
                visible: Hub.cfg.recent.length>1
                Layout.fillWidth: true; model: Hub.cfg.recent
                displayText: Theme.t("Recent consoles","最近の接続先")
                onActivated: i => { peer.text=Hub.cfg.recent[i]; net.invalid=false }
            }
            Label { text: Theme.t("PC network","PC のネットワーク"); font.bold: true }
            DropSelect { dark: Theme.dark; id: adapter; objectName: "lanSelector"; Layout.fillWidth: true; model: Hub.info.names.map(s => s.replace(/^Loopback(?= +127\.0\.0\.1$)/,Theme.t("Loopback","ループバック"))) }
            Label {
                visible: net.viewing || net.hostActive
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: Theme.t("Changing the network or active viewer address will end that connection.","ネットワークや受信中の接続先を変えると通信が終了します。")
                color: Theme.dim
            }
            DropSelect { dark: Theme.dark;
                id: modelChoice
                model: [Theme.t("Detect model automatically","機種を自動判定"),"New 3DS / New 2DS","3DS / 2DS"]
                Layout.fillWidth: true
            }
            RowLayout {
                Item { Layout.fillWidth: true }
                CmdButton { text: Theme.t("Cancel","キャンセル"); onClicked: net.close() }
                CmdButton { primary: true; text: Theme.t("Save","保存"); onClicked: net.save() }
            }
        }
    }
}
