import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
import QtQuick.Layouts
pragma ComponentBehavior: Bound
Rectangle {
    id: bar
    required property ApplicationWindow host
    required property int cornerRadius
    readonly property bool maximized: host.visibility === Window.Maximized
    required property bool customFrame
    required property bool streaming
    required property bool viewing
    signal halt()
    readonly property bool online: streaming || !!Hub.live.active
    readonly property bool busy: !!Hub.live.state && Hub.live.state !== "idle" && Hub.live.state !== "error"
    readonly property bool canStop: viewing || busy || !!Hub.cfg.input || !!Hub.live.active
    readonly property string status: streaming ? Theme.t("Receiving video","映像を受信中")
        : viewing ? Theme.t("Waiting for video","映像を待機中")
        : Hub.live.active && Hub.live.codec && Hub.cfg.video && !Hub.info.captureError ? Theme.t("Sharing screen","画面を共有中")
        : Hub.cfg.input ? Theme.t("PC control on","PC 操作を許可中")
        : Hub.live.active ? Theme.t("Connected","接続済み")
        : Hub.live.state === "confirm" ? Theme.t("Approval required","承認待ち")
        : busy ? Theme.t("Waiting for 3DS","接続を待機中") : Theme.t("Disconnected","未接続")
    property date now: new Date()
    Timer { running: bar.visible; repeat: true; interval: 10000; onTriggered: bar.now = new Date() }
    implicitHeight: 44
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.chromeTop }
        GradientStop { position: 1; color: Theme.chromeBase }
    }
    topLeftRadius: bar.cornerRadius
    topRightRadius: topLeftRadius
    function toggle(): void {
        if (bar.maximized) host.showNormal()
        else host.showMaximized()
    }
    Rectangle { width: parent.width; height: 1; y: parent.height-1; color: Theme.rule }
    Item {
        id: dragZone
        anchors.left: parent.left
        anchors.right: controls.left
        height: parent.height
        TapHandler {
            enabled: bar.customFrame
            acceptedButtons: Qt.LeftButton
            onDoubleTapped: bar.toggle()
        }
        DragHandler {
            enabled: bar.customFrame
            target: null
            acceptedButtons: Qt.LeftButton
            onActiveChanged: if (active) bar.host.startSystemMove()
        }
    }
    RowLayout {
        anchors.fill: dragZone
        anchors.leftMargin: 17
        anchors.rightMargin: 14
        spacing: 9
        Image { source: "dualink.svg"; sourceSize: Qt.size(54,54); Layout.preferredWidth: 25; Layout.preferredHeight: 25 }
        Label { text: "Dualink"; font.pixelSize: 18; color: Theme.ink; font.weight: Font.Bold }
        Rectangle { Layout.leftMargin: 7; Layout.rightMargin: 7; implicitWidth: 1; implicitHeight: 20; color: Theme.rule }
        Glyph {
            name: "wifi"
            ink: connection.color
            Layout.preferredWidth: 21; Layout.preferredHeight: 21
        }
        Label {
            id: connection
            color: bar.online ? Theme.green : bar.canStop ? Theme.blue : Theme.dim
            text: bar.status
            font.pixelSize: 14; font.weight: Font.DemiBold
        }
        Label {
            visible: bar.canStop && !!Hub.info.deviceName
            Layout.maximumWidth: Math.max(0,bar.width - 860)
            elide: Text.ElideRight
            textFormat: Text.PlainText
            text: Hub.info.deviceName
            color: Theme.dim; font.pixelSize: 13
        }
        CmdButton {
            objectName: "stopSession"
            visible: bar.canStop
            text: Theme.t("Stop all","すべて停止")
            symbol: "circle-stop"
            danger: true
            font.pixelSize: 13; horizontalPadding: 10; verticalPadding: 6
            hint: text + "   Ctrl + Shift + F12"
            onClicked: bar.halt()
        }
        Item { Layout.fillWidth: true }
        Label {
            visible: !bar.canStop || bar.width >= 860
            text: Qt.formatDate(bar.now, Theme.language === 6 ? "dd/MM" : Theme.language === 1 ? "MMM d" : "M/d")
            color: Theme.dim
            font.pixelSize: 14
        }
        Label {
            text: Qt.formatTime(bar.now, "HH:mm")
            font.weight: Font.DemiBold
            color: Theme.ink; font.pixelSize: 16
        }
        Rectangle { visible: bar.customFrame; Layout.leftMargin: 8; implicitWidth: 1; implicitHeight: 22; color: Theme.rule }
    }
    Row {
        id: controls
        anchors.top: parent.top; anchors.right: parent.right
        Repeater {
            model: bar.customFrame ? 3 : 0
            delegate: Button {
                id: caption
                required property int index
                objectName: ["windowMinimize","windowMaximize","windowClose"][index]
                width: 46; height: bar.height-1
                padding: 0
                readonly property color ink: index===2 && hovered ? "white" : Theme.ink
                Accessible.name: [Theme.t("Minimize","最小化"),bar.maximized ? Theme.t("Restore","元のサイズに戻す") : Theme.t("Maximize","最大化"),Theme.t("Close","閉じる")][index]
                ToolTip.visible: hovered
                ToolTip.delay: 650
                ToolTip.text: Accessible.name
                background: Rectangle {
                    topRightRadius: caption.index===2 ? bar.cornerRadius : 0
                    color: caption.hovered || caption.down ? (caption.index===2 ? "#ce313c" : Theme.rule) : "transparent"
                    border.color: caption.visualFocus ? Theme.blue : "transparent"
                }
                contentItem: Item {
                    Glyph {
                        anchors.centerIn: parent
                        width: 16; height: 16
                        name: caption.index === 0 ? "minus" : caption.index === 2 ? "x" : bar.maximized ? "copy" : "square"
                        ink: caption.ink
                    }
                }
                onClicked: {
                    if(index===0) bar.host.showMinimized()
                    else if(index===1) bar.toggle()
                    else bar.host.close()
                }
            }
        }
    }
}
