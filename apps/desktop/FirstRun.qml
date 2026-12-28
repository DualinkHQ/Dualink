pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

Popup {
    id: setup
    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose
    popupType: Popup.Item
    width: Math.min(862,parent.width-36)
    height: Math.min(506,parent.height-24)
    padding: 16
    Overlay.modal: Rectangle { color: "#ac091d34"; radius: Window.visibility===Window.Windowed ? 20 : 0 }
    background: Sheet { dark: Theme.dark; radius: 23 }
    property bool automatic
    property bool startup
    property bool shortcut
    property bool tray
    onAboutToShow: {
        automatic=DesktopService.autoUpdate
        startup=DesktopService.startup
        shortcut=DesktopService.shortcut || DesktopService.setupNeeded
        tray=DesktopService.closeToTray
    }
    RowLayout {
        anchors.fill: parent
        spacing: 22
        Sky {
            dark: Theme.dark
            radius: 15
            Layout.preferredWidth: setup.width*.33
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 13
                spacing: 4
                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 19
                    source: "dualink.svg"
                    sourceSize: Qt.size(144,144)
                    Layout.preferredWidth: 66; Layout.preferredHeight: 66
                }
                Label {
                    text: "Dualink"; color: "white"; font.bold: true; font.pixelSize: 35
                    style: Text.Raised; styleColor: "#246da0"
                    Layout.alignment: Qt.AlignHCenter
                }
                Loader {
                    active: setup.visible
                    Layout.fillHeight: true; Layout.fillWidth: true
                    sourceComponent: DeviceView {
                        monitor: null; deviceModel: Theme.model; shellColor: Theme.shell; innerColor: Theme.inside
                        lidAngle: 155; demo: false; interactive: false; dark: Theme.dark
                        initialYaw: -18; initialPitch: 28
                    }
                }
                Label {
                    text: "v" + Qt.application.version; font.bold: true
                    color: Theme.dark ? "white" : "#164766"
                    Layout.alignment: Qt.AlignHCenter
                    Layout.bottomMargin: 12
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rightMargin: 9; Layout.topMargin: 8; Layout.bottomMargin: 8
            spacing: 10
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap
                text: Theme.t("Welcome to Dualink","Dualink へようこそ")
                font.pixelSize: 25; font.bold: true; color: Theme.ink
            }
            Label {
                text: Theme.t("You can change these choices later in Settings.","あとから「設定」で変更できます。")
                wrapMode: Text.Wrap; Layout.fillWidth: true; color: Theme.dim; font.pixelSize: 14
            }
            ScrollView {
                id: options
                clip: true; contentWidth: availableWidth
                Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
                ColumnLayout {
                    width: options.availableWidth-12
                    spacing: 13
                    Option {
                        label: Theme.t("Language","表示言語")
                        key: "language"; kind: "choice"
                        choices: [Theme.t("System","システム")].concat(I18n.names)
                    }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.rule }
                    Option { label: Theme.t("Automatic updates","自動アップデート"); value: setup.automatic; onEdited: v => setup.automatic=v }
                    Option { label: Theme.t("Start with Windows","Windows起動時に自動起動"); value: setup.startup; onEdited: v => setup.startup=v }
                    Option { label: Theme.t("Desktop shortcut","デスクトップにアイコンを作成"); value: setup.shortcut; onEdited: v => setup.shortcut=v }
                    Option { label: Theme.t("Close to system tray","閉じるときにトレイに格納"); value: setup.tray; onEdited: v => setup.tray=v }
                }
            }
            Label {
                Layout.fillWidth: true; wrapMode: Text.Wrap; font.pixelSize: 13
                color: DesktopService.settingsError ? Theme.alert : Theme.dim
                text: DesktopService.settingsError ? Theme.t("Could not save settings. Check your desktop shortcut.","設定を保存できません。既存のショートカットを確認してください。")
                    : Theme.t("PC remote shares the screen when you connect.","PCリモートに接続すると画面の共有が始まります。")
            }
            CmdButton {
                objectName: "finishSetup"
                primary: true; symbol: "check"; Layout.fillWidth: true
                text: Theme.t("Start Dualink","設定を保存して始める")
                onClicked: if (DesktopService.configure(setup.automatic,setup.startup,setup.shortcut,setup.tray)) setup.close()
            }
        }
    }
}
