import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic
pragma ComponentBehavior: Bound
Rectangle {
    id: bar
    required property ApplicationWindow host
    required property int cornerRadius
    readonly property bool maximized: host.visibility === Window.Maximized
    implicitHeight: 41
    color: Theme.side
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
