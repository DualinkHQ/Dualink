import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer
PageBody {
    id: settings
    icon: "settings"
    readonly property string stateName: DesktopService.updateStatus
    function save(updates: bool, startup: bool, shortcut: bool, tray: bool): void {
        DesktopService.configure(updates,startup,shortcut,tray)
    }
    maxWidth: 880
    heading: Theme.t("Settings","設定")
    Sheet {
        dark: Theme.dark
        Layout.fillWidth: true
        implicitHeight: preferences.implicitHeight + 32
        ColumnLayout {
            id: preferences
            anchors.fill: parent; anchors.margins: 16
            spacing: 10
            Option { label: Theme.t("Language","表示言語"); kind: "choice"; key: "language"; objectName: "languageOption"; choices: [Theme.t("System","システム")].concat(I18n.names) }
            Option { label: Theme.t("Appearance","外観"); kind: "choice"; key: "theme"; choices: [Theme.t("System","システム"),Theme.t("Light","ライト"),Theme.t("Dark","ダーク")] }
            Option { label: Theme.t("Text size","文字の大きさ"); key: "scale"; kind: "range"; low: 85; high: 145; step: 5; suffix: "%" }
            Option { label: Theme.t("Animations","アニメーション"); key: "motion" }
        }
    }
    ColumnLayout {
        visible: Qt.platform.os === "windows"
        Layout.fillWidth: true
        spacing: 10
        Section { text: Theme.t("Windows & updates","Windowsとアップデート") }
        Option {
            label: Theme.t("Start with Windows","Windows起動時に自動起動")
            value: DesktopService.startup
            onEdited: v => settings.save(DesktopService.autoUpdate,v,DesktopService.shortcut,DesktopService.closeToTray)
        }
        Option {
            label: Theme.t("Desktop shortcut","デスクトップにアイコンを作成")
            value: DesktopService.shortcut
            onEdited: v => settings.save(DesktopService.autoUpdate,DesktopService.startup,v,DesktopService.closeToTray)
        }
        Option {
            label: Theme.t("Close to system tray","閉じるときにトレイに格納")
            value: DesktopService.closeToTray
            onEdited: v => settings.save(DesktopService.autoUpdate,DesktopService.startup,DesktopService.shortcut,v)
        }
        Label {
            visible: DesktopService.settingsError; color: Theme.alert; wrapMode: Text.Wrap; Layout.fillWidth: true
            text: Theme.t("Could not save settings. Check your desktop shortcut.","設定を保存できません。既存のショートカットを確認してください。")
        }
        Option {
            label: Theme.t("Automatic updates","自動アップデート")
            value: DesktopService.autoUpdate
            onEdited: v => settings.save(v,DesktopService.startup,DesktopService.shortcut,DesktopService.closeToTray)
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.dim
                text: "v" + Qt.application.version + "   " + ({
                    checking: Theme.t("Checking for updates…","更新を確認中…"),
                    downloading: Theme.t("Downloading…","ダウンロード中…") + " " + DesktopService.progress + "%",
                    current: Theme.t("Up to date","最新版です"),
                    ready: "v" + DesktopService.newVersion + "   " + Theme.t("Ready to install","更新の準備ができました"),
                    empty: Theme.t("No release available","公開中の更新はありません"),
                    invalid: Theme.t("Update verification failed","更新ファイルを検証できませんでした"),
                    offline: Theme.t("Cannot reach GitHub Releases","GitHub Releasesに接続できません"),
                    failed: Theme.t("Cannot install the update","更新を適用できません"),
                    installing: Theme.t("Installing…","インストール中…")
                }[settings.stateName] ?? Theme.t("Updates from GitHub Releases","GitHub Releasesから更新"))
            }
            CmdButton {
                objectName: "updateButton"
                symbol: "refresh-cw"
                primary: settings.stateName==="ready"
                enabled: !["checking","downloading","installing"].includes(settings.stateName)
                          && (!primary || (!Hub.live.active && !Hub.live.busy))
                text: primary ? Theme.t("Update and restart","更新して再起動") : Theme.t("Check for updates","更新を確認")
                onClicked: {
                    if (!primary) DesktopService.check()
                    else if (DesktopService.install(true)) DesktopService.exitRequested()
                }
            }
        }
        Label {
            Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.dim; font.pixelSize: Theme.captionSize
            visible: DesktopService.autoUpdate
            text: Theme.t("Downloads automatically and installs when you quit Dualink.","自動でダウンロードし、Dualinkを終了したときに更新します。")
        }
    }
    Section { text: Theme.t("Diagnostics","診断") }
    Option { label: Theme.t("NTR version","NTR のバージョン"); key: "runtime"; kind: "text"; hint: Theme.t("Unknown","不明") }
    Label { text: Hub.info.platform; color: Theme.dim; Layout.fillWidth: true; wrapMode: Text.Wrap }
    Label {
        textFormat: Text.PlainText; Layout.fillWidth: true; wrapMode: Text.Wrap; lineHeight: 1.5
        text: (Hub.info.review ? "" : Hub.cfg.local + "   TCP 49380 / UDP 49381\n")
            + (Hub.live.active ? Hub.live.peer + "  ·  " + Hub.live.device + "  ·  " + ((Hub.live.flags & 1) ? "New" : "Old") + "\n"
            + ["–","JPEG","H.264"][Hub.live.codec] + "   " + Hub.live.fps + " fps    " + Hub.live.kbps + " kb/s   "
            + "RTT " + (Hub.live.rtt < 0 ? "–" : Hub.live.rtt + " ms") + "\n"
            + Theme.t("Encode ","圧縮 ") + Number(Hub.live.encode).toFixed(2) + " ms   " + Theme.t("Queue ","キュー ") + Hub.live.queue
            + "    " + Theme.t("Skipped ","破棄 ") + Hub.live.skips + "\n" + Hub.live.stats : Theme.t("No active host session","PC への接続はありません"))
        color: Theme.dim
    }
    Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: "Ctrl + Shift + F12    " + Theme.t("Stop all input","すべての操作を停止"); color: Theme.dim }
    Section { text: "Dualink   " + Qt.application.version }
    Label {
        Layout.fillWidth: true; wrapMode: Text.Wrap; color: Theme.dim; lineHeight: 1.4
        text: "Lucide SVG (ISC / MIT) · licenses/Lucide.txt\nDualink UI CJK (OFL 1.1) · licenses/Noto.txt\nMIT · Mbed TLS 3.6.8 (Apache 2.0) · OpenH264 2.7.0 (BSD)\nQt 6.8.3 (LGPLv3) · FFmpeg 7.1 (LGPLv2.1+)\n"
            + Theme.t("Notices & corresponding sources","ライセンスと対応ソース") + "   licenses/Qt/README.md"
    }
    RowLayout {
        CmdButton { text: Theme.t("Licenses","ライセンス"); onClicked: Hub.run("licenses") }
        CmdButton { text: Theme.t("Releases","リリース"); onClicked: Qt.openUrlExternally("https://github.com/DualinkHQ/Dualink/releases") }
    }
}
