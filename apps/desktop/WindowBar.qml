import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
pragma ComponentBehavior: Bound
Rectangle {
    id: bar
    required property ApplicationWindow host
    readonly property bool maximized: host.visibility === Window.Maximized
    implicitHeight: 41
    color: Theme.side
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
        Row {
            anchors.left: parent.left; anchors.leftMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            Image { source: "dualink.png"; width: 23; height: 23; sourceSize: Qt.size(46,46) }
            Label { text: "Dualink"; font.pixelSize: 15; color: Theme.ink; font.weight: Font.DemiBold; height: 23; verticalAlignment: Text.AlignVCenter }
        }
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onDoubleTapped: bar.toggle()
        }
        DragHandler {
            target: null
            acceptedButtons: Qt.LeftButton
            onActiveChanged: if(active) bar.host.startSystemMove()
        }
    }
    Row {
        id: controls
        anchors.top: parent.top; anchors.right: parent.right
        Repeater {
            model: 3
            delegate: Button {
                id: caption
                required property int index
                objectName: ["windowMinimize","windowMaximize","windowClose"][index]
                width: 49; height: 40
                padding: 0
                readonly property color ink: index===2 && hovered ? "white" : Theme.ink
                Accessible.name: [Theme.t("Minimize","最小化"),bar.maximized ? Theme.t("Restore","元のサイズに戻す") : Theme.t("Maximize","最大化"),Theme.t("Close","閉じる")][index]
                ToolTip.visible: hovered
                ToolTip.delay: 650
                ToolTip.text: Accessible.name
                background: Rectangle {
                    color: caption.hovered || caption.down ? (caption.index===2 ? "#ce313c" : Theme.rule) : "transparent"
                    border.color: caption.visualFocus ? Theme.blue : "transparent"
                }
                contentItem: Item {
                    Rectangle {
                        visible: caption.index===0
                        anchors.centerIn: parent; width: 12; height: 1; color: caption.ink
                    }
                    Rectangle {
                        visible: caption.index===1 && bar.maximized
                        anchors.centerIn: parent; anchors.horizontalCenterOffset: 2; anchors.verticalCenterOffset: -2
                        width: 10; height: 10; color: "transparent"; border.color: caption.ink
                    }
                    Rectangle {
                        visible: caption.index===1
                        anchors.centerIn: parent
                        width: bar.maximized ? 10 : 11; height: width
                        color: caption.hovered ? Theme.rule : Theme.side
                        border.color: caption.ink
                    }
                    Rectangle { visible: caption.index===2; anchors.centerIn: parent; width: 15; height: 1.5; rotation: 45; color: caption.ink }
                    Rectangle { visible: caption.index===2; anchors.centerIn: parent; width: 15; height: 1.5; rotation: -45; color: caption.ink }
                }
                onClicked: {
                    if(index===0) bar.host.showMinimized()
                    else if(index===1) bar.toggle()
                    else bar.host.close()
                }
            }
        }
    }
    Repeater {
        model: [[-1,-1],[1,-1],[-1,1],[1,1],[0,-1],[0,1],[-1,0],[1,0]]
        delegate: MouseArea {
            id: grip
            required property var modelData
            readonly property int dx: modelData[0]
            readonly property int dy: modelData[1]
            readonly property int edges: (dx<0 ? Qt.LeftEdge : dx>0 ? Qt.RightEdge : 0) | (dy<0 ? Qt.TopEdge : dy>0 ? Qt.BottomEdge : 0)
            enabled: !bar.maximized
            readonly property int extent: dx && dy ? 8 : 4
            x: dx<0 ? 0 : dx>0 ? bar.host.width-extent : 8
            y: dy<0 ? 0 : dy>0 ? bar.host.height-extent : 8
            width: dx ? extent : bar.host.width-16
            height: dy ? extent : bar.host.height-16
            cursorShape: dx===0 ? Qt.SizeVerCursor : dy===0 ? Qt.SizeHorCursor : dx===dy ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            onPressed: bar.host.startSystemResize(edges)
        }
    }
}
