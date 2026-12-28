import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
Popup {
    popupType: Popup.Item
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: "#7608101c" }
    enter: Reveal {}
    exit: Dismiss {}
    id: sheet
    property bool adding: false
    property bool viewerOnly: false
    property bool deleting: false
    property string warning
    property bool activeConnection: false
    signal beforeChange()
    signal pairDevice()
    signal network()
    function show(add: bool): void {
        adding=add
        deleting=false
        warning=""
        viewerOnly=false
        deviceName.text=add ? "" : Hub.info.deviceName
        address.text=""
        open()
        deviceName.forceActiveFocus()
    }
    function commit(): void {
        if (!adding && !deleting) {
            if(Hub.renameDevice(deviceName.text)) close()
            else warning=Theme.t("Enter a device name.","名前を入力してください。")
            return
        }
        if (adding && viewerOnly && !Hub.validAddress(address.text)) {
            warning=Theme.t("Enter the local IPv4 address of the 3DS.","3DS の LAN 内の IP アドレスを入力してください。")
            address.forceActiveFocus()
            return
        }
        if (Hub.live.busy || Hub.live.state === "confirm") {
            warning=Theme.t("Finish the transfer or pairing first.","転送またはペアリングを完了してください。")
            return
        }
        beforeChange()
        const ok=deleting ? Hub.removeDevice() : Hub.addDevice(deviceName.text,viewerOnly ? address.text : "")
        if (!ok) { warning=Theme.t("Could not save the device. Check file permissions.","保存に失敗しました。書き込み権限を確認してください。"); return }
        close()
        if (adding && !viewerOnly) pairDevice()
    }
    modal: true
    focus: true
    padding: 24
    width: Math.min(480,parent.width-32)
    height: Math.min(parent.height-30,layout.implicitHeight+48)
    background: Rectangle { radius: 15; color: Theme.bg; border.color: Theme.rule }
    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            id: layout
            width: scroll.availableWidth-6
            spacing: 15
            Label {
                text: sheet.adding ? Theme.t("Add device","デバイスを追加") : sheet.deleting ?
                      Theme.t("Remove this device?","この本体の登録を解除しますか？") : Theme.t("Manage device","デバイスの管理")
                font.pixelSize: 21; font.bold: true
                Layout.fillWidth: true; wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                color: Theme.dim; lineHeight: 1.2
                textFormat: Text.PlainText
                text: sheet.deleting ? Hub.info.deviceName + Theme.t(" will lose its saved pairing on this PC. Other devices stay registered."," の登録と保存した鍵をこの PC から削除します。他の本体には影響しません。")
                    : sheet.adding ? Theme.t("Give each console a name. The address, pairing and colors are saved separately.","同じ機種でも名前で区別できます。IP、ペアリング、カラーは本体ごとに保存します。")
                    : (Hub.cfg.ip || Theme.t("IP not set","IP 未設定")) + "    ·    " + (Hub.live.paired ? Theme.t("Paired","ペアリング済み") : Theme.t("Not paired","未ペアリング"))
            }
            RoundedField { dark: Theme.dark;
                id: deviceName
                visible: !sheet.deleting
                Layout.fillWidth: true
                Accessible.name: Theme.t("Device name","デバイス名")
                placeholderText: Theme.t("Name, e.g. Blue 3DS XL","名前（例：青い New 3DS LL）")
                maximumLength: 32
                selectByMouse: true
                onAccepted: { if(sheet.adding&&sheet.viewerOnly) address.forceActiveFocus(); else sheet.commit() }
            }
            ColumnLayout {
                visible: sheet.adding
                Layout.fillWidth: true
                spacing: 4
                RadioButton { text: Theme.t("Pair with a 4-digit PIN","4桁の PIN でペアリング"); checked: !sheet.viewerOnly; onClicked: sheet.viewerOnly=false }
                RadioButton { text: Theme.t("Game viewing only · Use an IP address","ゲームを映すだけ（IP で登録）"); checked: sheet.viewerOnly; onClicked: sheet.viewerOnly=true }
                RoundedField { dark: Theme.dark;
                    id: address; Layout.fillWidth: true
                    visible: sheet.viewerOnly; selectByMouse: true
                    placeholderText: Theme.t("3DS IP address","3DS の IP アドレス"); onAccepted: sheet.commit()
                }
            }
            RowLayout {
                visible: !sheet.adding && !sheet.deleting
                CmdButton { text: Theme.t("Connection settings","接続設定"); onClicked: {sheet.close();sheet.network()} }
                CmdButton { text: Theme.t("Remove device","登録を解除"); danger: true; quiet: true; onClicked: sheet.deleting=true }
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                visible: !!sheet.warning || ((sheet.adding||sheet.deleting) && sheet.activeConnection)
                color: Theme.alert
                text: sheet.warning || Theme.t("This will stop the current session.","今の接続を終了してから切り替えます。")
            }
            RowLayout {
                Item { Layout.fillWidth: true }
                CmdButton { text: Theme.t("Cancel","キャンセル"); onClicked: sheet.close() }
                CmdButton {
                    accent: !sheet.deleting
                    danger: sheet.deleting
                    text: sheet.deleting ? Theme.t("Remove","解除する") : sheet.adding ?
                          (sheet.viewerOnly ? Theme.t("Add","追加する") : Theme.t("Show PIN","PIN を表示")) : Theme.t("Save name","名前を保存")
                    onClicked: sheet.commit()
                }
            }
        }
    }
}
