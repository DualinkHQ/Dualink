pragma ComponentBehavior: Bound
import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
Rectangle {
    id: root
    required property int current
    required property bool rounded
    required property bool streaming
    required property bool viewing
    bottomLeftRadius: rounded ? 16 : 0
    signal navigate(int page)
    signal halt()
    color: Theme.side
    readonly property bool shortRail: width < 140
    readonly property var names: [Theme.t("Home","ホーム"), Theme.t("Game viewer","ゲームビューア"),
        Theme.t("PC remote","PC リモート"), Theme.t("Controller","コントローラー"),
        Theme.t("Action panel","操作パネル"), Theme.t("Files","ファイル"), Theme.t("Settings","設定")]
    readonly property var icons: ["house","monitor-play","monitor-up","gamepad-2","layout-grid","folder","settings"]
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
                text: root.shortRail ? "" : root.names[index]
                Accessible.name: root.names[index]
                spacing: 11
                leftPadding: root.shortRail ? 0 : 12
                rightPadding: 0
                font.weight: selected ? Font.DemiBold : Font.Medium
                font.pixelSize: Math.round(14 * Math.min(Theme.scale,1.16))
                palette.buttonText: selected ? Theme.blue : Theme.ink
                background: Rectangle {
                    radius: 11
                    color: nav.selected ? Theme.tint : nav.hovered ? Theme.rule : "transparent"
                    Behavior on color { enabled: Motion.enabled; ColorAnimation { duration: 115 } }
                    border.width: nav.visualFocus ? 2 : 0
                    border.color: Theme.blue
                }
                contentItem: RowLayout {
                    spacing: 11
                    Glyph {
                        name: root.icons[nav.index]
                        ink: nav.selected ? Theme.blue : Theme.dim
                        Layout.preferredWidth: 21; Layout.preferredHeight: 21
                        Layout.alignment: Qt.AlignHCenter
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
        Rectangle {
            id: sessionBar
            readonly property bool online: root.streaming || !!Hub.live.active
            readonly property color tint: online ? Theme.green : Theme.blue
            Layout.fillWidth: true
            Layout.preferredHeight: root.shortRail ? 46 : 106
            visible: root.viewing || !!Hub.live.active || Hub.live.state === "listening" || !!Hub.cfg.input
            color: root.shortRail ? "transparent" : Theme.bg
            border.color: root.shortRail ? "transparent" : Theme.rule
            radius: 15
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: root.shortRail ? 2 : 9
                spacing: 6
                RowLayout {
                    visible: !root.shortRail
                    Layout.fillWidth: true; spacing: 9
                    Rectangle {
                        implicitWidth: 32; implicitHeight: 32
                        radius: 10; color: Qt.alpha(sessionBar.tint,0.12)
                        Glyph {
                            anchors.centerIn: parent
                            name: root.viewing ? "monitor-play" : Hub.cfg.input ? "mouse-pointer-2" : "radio"
                            ink: sessionBar.tint; width: 18; height: 18
                        }
                    }
                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true
                        Label {
                            text: Hub.info.deviceName || (root.viewing ? Theme.t("Game viewer","ゲームビューア") : Theme.t("PC remote","PC リモート"))
                            Layout.fillWidth: true; font.weight: Font.DemiBold; font.pixelSize: 13
                            color: Theme.ink; textFormat: Text.PlainText; elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true; elide: Text.ElideRight
                            text: root.streaming ? Theme.t("Receiving video","映像を受信中")
                                : root.viewing ? Theme.t("Waiting for video","映像を待機中")
                                : Hub.cfg.input ? Theme.t("PC control on","PC 操作を許可中")
                                : Hub.live.active ? Theme.t("Connected","接続中") : Theme.t("Waiting for 3DS","接続を待機中")
                            color: sessionBar.tint; font.pixelSize: 12
                        }
                    }
                }
                Button {
                    id: halt
                    objectName: "stopSession"
                    Accessible.name: Theme.t("Stop all","すべて停止")
                    Layout.fillWidth: true
                    Layout.preferredHeight: 35
                    ToolTip.visible: hovered
                    ToolTip.text: Accessible.name + "  Ctrl + Shift + F12"
                    readonly property color tone: Theme.dark ? "#ffa8a5" : "#ab272c"
                    background: Rectangle {
                        radius: 10
                        color: Qt.alpha(halt.tone,halt.down ? .25 : halt.hovered ? .16 : .09)
                        border.color: halt.visualFocus ? halt.tone : "transparent"
                    }
                    contentItem: Item {
                        Row {
                            anchors.centerIn: parent; spacing: 6
                            Glyph { name: "circle-stop"; ink: halt.tone; width: 17; height: 17; anchors.verticalCenter: parent.verticalCenter }
                            Label { text: halt.Accessible.name; visible: !root.shortRail; color: halt.tone; font.pixelSize: 13; font.weight: Font.DemiBold }
                        }
                    }
                    onClicked: root.halt()
                }
            }
        }
    }
}
