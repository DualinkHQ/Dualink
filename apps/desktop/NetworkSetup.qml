import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
Popup {
    id: net
    property bool hostActive: false
    property bool viewing: false
    property bool invalid: false
    modal: true
    focus: true
    width: Math.min(530,parent.width-32)
    height: Math.min(parent.height-30,layout.implicitHeight+48)
    padding: 23
    background: Rectangle { radius: 14; color: Theme.bg; border.color: Theme.rule }
    onOpened: {
        net.invalid=false
        peer.text=Hub.cfg.ip
        adapter.currentIndex=Hub.info.ips.indexOf(Hub.cfg.local)
        modelChoice.currentIndex=Hub.cfg.model
    }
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
            Label { text: Theme.t("Connection settings","接続設定"); font.pixelSize: 21; font.bold: true }
            Label { text: Theme.t("3DS IP address","3DS の IP アドレス"); font.bold: true }
            TextField {
                id: peer
                objectName: "consoleAddress"
                Layout.fillWidth: true
                placeholderText: Theme.t("Enter the IP shown on the 3DS","3DS に表示された IP を入力")
                selectByMouse: true
                onAccepted: net.save()
                onTextEdited: net.invalid=false
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                color: net.invalid ? Theme.alert : Theme.dim
                text: net.invalid ? Theme.t("Enter a valid local address for the console.","3DS の LAN 内の IP を入力してください。") :
                     Theme.t("The address is filled in after pairing. You can also enter it manually.","ペアリング済みなら自動入力されます。IP が変わったらここで変更できます。")
            }
            ComboBox {
                visible: Hub.cfg.recent.length>1
                Layout.fillWidth: true; model: Hub.cfg.recent
                displayText: Theme.t("Recent consoles","最近の接続先")
                onActivated: i => { peer.text=Hub.cfg.recent[i]; net.invalid=false }
            }
            Label { text: Theme.t("PC network","PC のネットワーク"); font.bold: true }
            ComboBox { id: adapter; Layout.fillWidth: true; model: Hub.info.names }
            Label {
                visible: net.viewing || net.hostActive
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: Theme.t("Changing the network or active viewer address will end that connection.","ネットワークや受信中の接続先を変えると通信が終了します。")
                color: Theme.dim
            }
            ComboBox {
                id: modelChoice
                model: [Theme.t("Detect model automatically","機種を自動判定"),"New 3DS / New 2DS","3DS / 2DS"]
                Layout.fillWidth: true
            }
            RowLayout {
                CmdButton { visible: !!Hub.live.paired; text: Theme.t("Forget device","登録を解除"); danger: true; quiet: true; onClicked: { Hub.run("forget"); net.close() } }
                Item { Layout.fillWidth: true }
                CmdButton { text: Theme.t("Cancel","キャンセル"); onClicked: net.close() }
                CmdButton { accent: true; text: Theme.t("Save","保存"); onClicked: net.save() }
            }
        }
    }
}
