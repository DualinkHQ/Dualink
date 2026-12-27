import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
PageBody {
    id: root
    signal navigate(int index)
    signal configureDevice()
    heading: Theme.t("Connections","接続")
    subheading: Theme.t("Use the same trusted local network on both devices.","PC と 3DS を同じ信頼できる LAN に接続します。")
    readonly property string state: Hub.live.state ?? "idle"
    readonly property bool standby: state === "idle" || state === "error"
    Option {
        kind: "choice"
        label: Theme.t("PC network","PC のネットワーク")
        choices: Hub.info.names
        value: Hub.info.ips.indexOf(Hub.cfg.local)
        enabled: root.standby
        onEdited: index => Hub.set("local",Hub.info.ips[index])
    }
    Section { text: Theme.t("Use your PC from a 3DS","3DS から PC を操作") }
    Label {
        Layout.fillWidth: true
        text: Theme.t("Open Dualink on the handheld, select this PC and enter the pairing key. Screen sharing and input each need your permission.",
            "3DS で Dualink を開き、この PC を選んでペアリングキーを入力します。映像と操作は個別に許可できます。")
        wrapMode: Text.Wrap; color: Theme.dim; lineHeight: 1.3
    }
    RowLayout {
        visible: root.standby
        spacing: 10
        CmdButton { text: Theme.t("Pair a device","端末をペアリング"); accent: true; onClicked: Hub.run("pair") }
        CmdButton { visible: !!Hub.live.paired; text: Theme.t("Wait for saved device","登録端末を待つ"); onClicked: Hub.run("listen") }
        CmdButton { visible: !!Hub.live.paired; danger: true; quiet: true; text: Theme.t("Forget","許可を取り消す"); onClicked: Hub.run("forget") }
    }
    Rectangle {
        visible: !root.standby
        Layout.fillWidth: true
        implicitHeight: detail.implicitHeight + 32
        color: Theme.side; radius: 10
        ColumnLayout {
            id: detail
            anchors.fill: parent; anchors.margins: 16; spacing: 12
            Label {
                color: Theme.ink; textFormat: Text.PlainText
                text: (root.state === "confirm" ? Theme.t("Allow this 3DS?  ","この 3DS を許可しますか？  ")
                    : root.state === "authenticating" ? Theme.t("Authenticating","認証中") : Hub.live.active ? Theme.t("Connected   ","接続中   ")
                    : Theme.t("Waiting for a handheld","3DS の接続を待っています")) + (Hub.live.device ?? "")
            }
            Label {
                visible: !!Hub.live.code && root.state === "listening"
                text: String(Hub.live.code).replace(/(.{4})/g,"$1 ") + "   " + Hub.live.ttl + " s"
                font.family: "Consolas"; font.pixelSize: 17; color: Theme.blue
            }
            RowLayout {
                CmdButton { visible: root.state === "confirm"; text: Theme.t("Allow","許可"); accent: true; onClicked: Hub.run("yes") }
                CmdButton { visible: !!Hub.live.active; text: Theme.t("PC remote","PC リモート"); accent: true; onClicked: root.navigate(2) }
                CmdButton { text: Theme.t("Disconnect","切断"); onClicked: Hub.run("stop") }
                CmdButton { visible: !!Hub.live.paired; text: Theme.t("Revoke","許可を取り消す"); danger: true; onClicked: Hub.run("forget") }
            }
        }
    }
    Label {
        visible: !!Hub.live.detail
        Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.alert
        text: ({"Bind":Theme.t("Cannot listen. Check the adapter and TCP 49380.","ネットワークと TCP 49380 の使用状況を確認してください。"),
            "Expired":Theme.t("Key expired. Start pairing again.","期限が切れました。再度ペアリングしてください。"),
            "Limit":Theme.t("Five failed attempts. Start again.","認証に5回失敗しました。待受を再開してください。"),
            "TLS":Theme.t("Authentication failed. Check the pairing key.","認証に失敗しました。キーを確認してください。"),
            "Retry":Theme.t("Disconnected. Waiting for reconnection.","切断されました。再接続を待っています。"),
            "Permission":Theme.t("Check operating system input permission.","OS の入力権限を確認してください。"),
            "Audio":Theme.t("Cannot open audio output.","音声デバイスを開けません。"),
            "Crop":Theme.t("Check the capture rectangle.","取得範囲を確認してください。")})[Hub.live.detail] ?? ""
    }
    Section { text: Theme.t("View a game on this PC","実機のゲームを PC に表示") }
    Label {
        Layout.fillWidth: true
        text: Theme.t("Close Dualink on the handheld. Start NTR-HR and the game. Enable Luma InputRedirection separately for control. These services are unencrypted.",
            "本体の Dualink を終了し、NTR-HR とゲームを起動します。操作には Luma の InputRedirection も必要です。これらの通信は暗号化されません。")
        wrapMode: Text.Wrap; color: Theme.dim; lineHeight: 1.3
    }
    RowLayout {
        spacing: 10
        Label { text: "3DS IPv4"; color: Theme.dim }
        ComboBox {
            id: target
            Layout.minimumWidth: 146
            Layout.fillWidth: true
            editable: true
            model: Hub.cfg.recent
            editText: Hub.cfg.ip
            Accessible.name: Theme.t("3DS address","3DS の IP アドレス")
            onAccepted: Hub.set("ip",editText)
            onActivated: index => Hub.set("ip",currentText)
            onActiveFocusChanged: if (!activeFocus && editText !== Hub.cfg.ip) Hub.set("ip",editText)
        }
        ComboBox {
            model: [Theme.t("Model unknown","機種不明"),"New 3DS / 2DS","Old 3DS / 2DS"]
            currentIndex: Hub.cfg.model
            onActivated: index => Hub.set("model",index)
        }
        CmdButton {
            text: Theme.t("Open viewer","ビューアを開く")
            onClicked: { Hub.set("ip",target.editText); root.navigate(1) }
        }
    }
    Option { label: Theme.t("Runtime version","ランタイムの版"); key: "runtime"; kind: "text"; hint: Theme.t("Unknown","不明") }
    RowLayout {
        Label { text: Theme.t("3D device","3D 本体"); color: Theme.dim }
        Label { text: Theme.models[Theme.model]; font.bold: true }
        Label {
            Layout.fillWidth: true
            text: Hub.cfg.deviceMode ? Theme.t("Manual","手動") : Theme.detected >= 0 ? Theme.t("Paired model","登録機種") : Theme.t("Preview","プレビュー")
            color: Theme.dim
        }
        CmdButton { text: Theme.t("Model & finish","機種とカラー"); onClicked: root.configureDevice() }
    }
}

