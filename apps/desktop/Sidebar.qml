pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
Rectangle {
    id: root
    required property int current
    required property bool viewing
    signal navigate(int page)
    signal halt()
    color: Theme.side
    readonly property bool shortRail: width < 140
    readonly property var names: [Theme.t("Home","ホーム"), Theme.t("Game viewer","ゲームビューア"),
        Theme.t("PC remote","PC リモート"), Theme.t("Controller","コントローラー"),
        Theme.t("Action panel","操作パネル"), Theme.t("Files","ファイル"), Theme.t("Settings","設定")]
    readonly property var icons: ["connect","viewer","remote","pad","panel","files","settings"]
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.shortRail ? 9 : 14
        spacing: 5
        RowLayout {
            visible: Qt.platform.os !== "windows"
            Layout.leftMargin: 8
            Layout.topMargin: 9
            Layout.bottomMargin: 28
            spacing: 11
            Image { source: "dualink.png"; sourceSize: Qt.size(64,64); Layout.preferredWidth: 32; Layout.preferredHeight: 32 }
            Label { visible: !root.shortRail; text: "Dualink"; font.pixelSize: 21; font.weight: Font.Bold; color: Theme.ink }
        }
        Repeater {
            model: 7
            delegate: Button {
                required property int index
                id: nav
                property bool selected: root.current === index
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                Layout.topMargin: index === 6 ? 14 : 0
                flat: true
                icon.width: 21
                icon.height: 21
                icon.source: "icons/" + root.icons[index] + ".svg"
                icon.color: selected ? Theme.blue : Theme.dim
                text: root.shortRail ? "" : root.names[index]
                Accessible.name: root.names[index]
                spacing: 11
                leftPadding: root.shortRail ? 0 : 12
                rightPadding: 0
                font.weight: selected ? Font.DemiBold : Font.Medium
                font.pixelSize: Math.round(14 * Math.min(Theme.scale,1.16))
                palette.buttonText: selected ? Theme.blue : Theme.ink
                background: Rectangle {
                    radius: 8
                    color: nav.selected ? Theme.tint : nav.hovered ? Theme.rule : "transparent"
                    border.width: nav.visualFocus ? 2 : 0
                    border.color: Theme.blue
                }
                contentItem: RowLayout {
                    spacing: 11
                    Button {
                        display: AbstractButton.IconOnly
                        flat: true
                        padding: 0
                        background: null
                        focusPolicy: Qt.NoFocus
                        enabled: false
                        icon.source: nav.icon.source
                        icon.color: nav.icon.color
                        icon.width: 21; icon.height: 21
                        Layout.preferredWidth: 22
                        Layout.alignment: Qt.AlignHCenter
                        opacity: 1
                    }
                    Label {
                        visible: !root.shortRail
                        Layout.fillWidth: true
                        text: nav.text
                        color: nav.selected ? Theme.blue : Theme.ink
                        font: nav.font
                        elide: Text.ElideRight
                    }
                }
                ToolTip.visible: hovered && root.shortRail
                ToolTip.text: root.names[index]
                onClicked: root.navigate(index)
            }
        }
        Item { Layout.fillHeight: true }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.rule }
        Label {
            visible: !!Hub.cfg.input
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.topMargin: 4
            text: root.shortRail ? "IN" : Theme.t("PC control enabled","PC 操作を許可中")
            font.weight: Font.DemiBold
            color: Theme.blue
            font.pixelSize: 13
        }
        RowLayout {
            Layout.topMargin: 10
            Layout.leftMargin: 10
            visible: !root.shortRail && (!!Hub.live.active || root.viewing || Hub.live.state === "listening")
            spacing: 8
            Rectangle {
                implicitWidth: 8; implicitHeight: 8; radius: 4
                color: Hub.live.active ? Theme.green : Hub.live.state === "listening" ? Theme.blue : Theme.dim
            }
            Label {
                Layout.fillWidth: true
                text: root.viewing ? Theme.t("Game viewer","ゲームビューア") : Hub.live.active ? Hub.live.device : Theme.t("Waiting for 3DS","3DS の接続待ち")
                textFormat: Text.PlainText
                font.pixelSize: 13
                color: Theme.dim
                elide: Text.ElideRight
            }
        }
        CmdButton {
            visible: root.viewing || !!Hub.live.active || Hub.live.state === "listening" || !!Hub.cfg.input
            Layout.fillWidth: true
            quiet: true
            danger: Hub.live.active || Hub.cfg.input
            text: root.shortRail ? "■" : Theme.t("Stop all","すべて停止")
            Accessible.name: Theme.t("Stop all","すべて停止")
            ToolTip.visible: hovered
            ToolTip.text: "Ctrl + Shift + F12"
            onClicked: root.halt()
        }
    }
}

