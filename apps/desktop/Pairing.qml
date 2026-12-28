import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ColumnLayout {
    id: root
    signal requestStart(bool pair)
    signal editNetwork()
    readonly property string state: Hub.live.state ?? "idle"
    readonly property bool standby: state === "idle" || state === "error"
    Layout.fillWidth: true
    spacing: 12
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: details.implicitHeight+32
        color: Theme.side
        radius: 12
        ColumnLayout {
            id: details
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12
            Label {
                Layout.fillWidth: true
                font.pixelSize: 18; font.weight: Font.DemiBold
                textFormat: Text.PlainText
                color: Hub.live.active ? Theme.green : Theme.ink
                text: Hub.live.active ? (Hub.live.device + Theme.t(" connected"," と接続中"))
                    : root.state === "confirm" ? Theme.t("Allow this console?  ","この本体を許可しますか？  ") + Hub.live.device
                    : root.state === "authenticating" ? Theme.t("Checking connection…","認証中…")
                    : !root.standby ? Theme.t("Waiting for your 3DS","3DS の接続を待っています")
                    : Hub.live.paired ? Theme.t("Your paired 3DS","登録済みの 3DS") : Theme.t("Connect your 3DS","3DS をつなぐ")
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                lineHeight: 1.23
                color: Theme.dim
                text: Hub.live.active ? Theme.t("Choose what to share below. To play a game, select Play on PC on your console.","下で共有する内容を選びます。ゲームに切り替えるときは本体の「ゲームを映す」を押します。")
                    : root.state === "confirm" ? Theme.t("Approve only the device you just paired.","いま自分で接続した本体か確認してください。")
                    : root.standby ? Theme.t("Open Dualink on the console and choose Control PC.","本体の Dualink を開き、「PC を操作する」を選びます。")
                    : Hub.live.code ? Theme.t("Choose this PC on the 3DS and enter this PIN.","3DS でこの PC を選び、次の PIN を入力してください。")
                    : Theme.t("Choose Reconnect on the 3DS. No PIN needed.","3DS で「再接続」を押してください。PIN は不要です。")
            }
            RowLayout {
                visible: !!Hub.live.code && root.state === "listening"
                spacing: 16
                Label { text: "PIN"; color: Theme.dim; font.bold: true }
                Label { text: Hub.live.code ?? ""; color: Theme.blue; font.pixelSize: 36; font.weight: Font.Bold; font.letterSpacing: 7 }
                Label { text: (Hub.live.ttl ?? 0)+Theme.t(" s left"," 秒"); color: Theme.dim }
            }
            RowLayout {
                spacing: 6
                CmdButton {
                    visible: root.standby
                    accent: true
                    text: Hub.live.paired ? Theme.t("Reconnect","再接続") : Theme.t("Show PIN","PIN を表示")
                    onClicked: root.requestStart(!Hub.live.paired)
                }
                CmdButton {
                    visible: !!Hub.live.paired && (root.standby || (root.state === "listening" && !Hub.live.code))
                    text: Theme.t("New PIN","新しい PIN")
                    onClicked: root.requestStart(true)
                }
                CmdButton { visible: root.state === "confirm"; accent: true; text: Theme.t("Allow","許可"); onClicked: Hub.run("yes") }
                CmdButton { visible: !root.standby; text: Hub.live.active ? Theme.t("Disconnect","切断") : Theme.t("Cancel","キャンセル"); onClicked: Hub.run("stop") }
                Item { Layout.fillWidth: true }
                Label { visible: !Hub.info.review; text: "PC  "+Hub.cfg.local; color: Theme.dim; font.pixelSize: 12 }
                CmdButton { quiet: true; text: Theme.t("Network","接続設定"); onClicked: root.editNetwork() }
            }
        }
    }
    Label {
        visible: !!Hub.live.detail
        Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.alert
        text: ({"Bind":Theme.t("Cannot listen. Check the adapter and TCP 49380.","ネットワークと TCP 49380 の使用状況を確認してください。"),
            "Expired":Theme.t("Key expired. Start pairing again.","期限が切れました。再度ペアリングしてください。"),
            "Limit":Theme.t("Five failed attempts. Start again.","認証に5回失敗しました。待受を再開してください。"),
            "TLS":Theme.t("Authentication failed. Check the 4-digit PIN.","認証に失敗しました。PINを確認してください。"),
            "Retry":Theme.t("Disconnected. Waiting for reconnection.","切断されました。再接続を待っています。"),
            "Permission":Theme.t("Check operating system input permission.","OS の入力権限を確認してください。"),
            "Audio":Theme.t("Cannot open audio output.","音声デバイスを開けません。"),
            "Crop":Theme.t("Check the capture rectangle.","取得範囲を確認してください。")})[Hub.live.detail] ?? ""
    }
}
