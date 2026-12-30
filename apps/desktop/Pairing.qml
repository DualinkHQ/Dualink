import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer
ColumnLayout {
    id: root
    required property bool wide
    signal requestStart(bool pair)
    signal editNetwork()
    readonly property string state: Hub.live.state ?? "idle"
    readonly property bool standby: state === "idle" || state === "error"
    Layout.fillWidth: true
    spacing: 12
    Sheet {
        Layout.fillWidth: true
        implicitHeight: details.implicitHeight+36
        dark: Theme.dark
        ColumnLayout {
            id: details
            anchors.fill: parent
            anchors.margins: 18
            spacing: root.wide && root.width > 318 ? 15 : 10
            Row {
                visible: root.wide
                Layout.alignment: Qt.AlignHCenter
                spacing: 10
                readonly property int size: root.width > 318 ? 82 : 58
                Image { source: "icons/connect.svg"; sourceSize: Qt.size(192,192); width: parent.size; height: width }
                Glyph {
                    anchors.verticalCenter: parent.verticalCenter
                    name: Hub.live.active ? "circle-check" : "arrow-left-right"
                    ink: Hub.live.active ? Theme.green : Theme.blue; width: 29; height: 29
                }
                Image { source: "icons/remote.svg"; sourceSize: Qt.size(192,192); width: parent.size; height: width }
            }
            Label {
                Layout.fillWidth: true
                font.pixelSize: Math.round(19*Theme.scale); font.weight: Font.Bold
                horizontalAlignment: root.wide ? Text.AlignHCenter : Text.AlignLeft
                wrapMode: Text.Wrap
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
                horizontalAlignment: root.wide ? Text.AlignHCenter : Text.AlignLeft
                color: Theme.dim
                text: Hub.live.active ? Theme.t("Choose what to share. To play a game, select Play on PC on your console.","共有する内容を選びます。ゲームに切り替えるときは本体の「ゲームを映す」を押します。")
                    : root.state === "confirm" ? Theme.t("Allow only your own console. Screen sharing starts on connection.","自分の本体か確認してください。許可すると画面の共有が始まります。")
                    : root.standby ? Theme.t("Open Dualink on the console and choose Control PC.","本体の Dualink を開き、「PC を操作する」を選びます。")
                    : Hub.live.code ? Theme.t("Choose this PC on the 3DS and enter this PIN.","3DS でこの PC を選び、次の PIN を入力してください。")
                    : Theme.t("Choose Reconnect on the 3DS. No PIN needed.","3DS で「再接続」を押してください。PIN は不要です。")
            }
            RowLayout {
                visible: !!Hub.live.code && root.state === "listening"
                Layout.alignment: Qt.AlignHCenter
                spacing: 12
                Label { text: "PIN"; color: Theme.dim; font.bold: true; font.pixelSize: 15 }
                Label { text: Hub.live.code ?? ""; color: Theme.blue; font.pixelSize: root.wide ? 31 : 36; font.weight: Font.Bold; font.letterSpacing: 7 }
                Label { text: (Hub.live.ttl ?? 0)+Theme.t(" s left"," 秒"); color: Theme.dim; font.pixelSize: 14 }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                CmdButton {
                    Layout.fillWidth: root.wide
                    objectName: "startPairing"
                    accent: "#00825d"
                    visible: root.standby
                    primary: true
                    text: Hub.live.paired ? Theme.t("Reconnect","再接続") : Theme.t("Show PIN","PIN を表示")
                    onClicked: root.requestStart(!Hub.live.paired)
                }
                CmdButton {
                    visible: !!Hub.live.paired && (root.standby || (root.state === "listening" && !Hub.live.code))
                    text: Theme.t("New PIN","新しい PIN")
                    onClicked: root.requestStart(true)
                }
                CmdButton { Layout.fillWidth: root.wide; visible: root.state === "confirm"; primary: true; text: Theme.t("Allow","許可"); onClicked: Hub.run("yes") }
                CmdButton { Layout.fillWidth: root.wide; visible: !root.standby; text: Hub.live.active ? Theme.t("Disconnect","切断") : Theme.t("Cancel","キャンセル"); onClicked: Hub.run("stop") }
            }
            RowLayout {
                Layout.fillWidth: true
                Label { Layout.fillWidth: true; text: "PC   "+Hub.cfg.local; color: Theme.dim; font.pixelSize: 13 }
                CmdButton {
                    symbol: "sliders-horizontal"; quiet: true; horizontalPadding: 7; verticalPadding: 5
                    text: Theme.t("Network","接続設定")
                    onClicked: root.editNetwork()
                }
            }
        }
    }
    ColumnLayout {
        visible: !!Hub.info.saveFailed
        Layout.fillWidth: true
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.alert
            text: Theme.t("Could not save pairing. Try again before switching devices or quitting Dualink.",
                          "ペアリングを保存できませんでした。本体の切り替えや終了の前に、もう一度保存してください。")
        }
        CmdButton {
            text: Theme.t("Try again","再試行")
            onClicked: Hub.run("retrySave")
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
