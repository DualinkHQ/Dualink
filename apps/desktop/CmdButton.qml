import QtQuick
import Dualink.Viewer
import QtQuick.Controls.Basic

Button {
    id: root
    property string symbol
    readonly property int iconSpace: symbol.length ? (text.length ? 23 : 17) : 0
    property bool accent: false
    property bool danger: false
    property bool quiet: false
    horizontalPadding: 15
    verticalPadding: 9
    focusPolicy: Qt.StrongFocus
    opacity: enabled ? 1 : 0.45
    contentItem: Item {
        implicitWidth: caption.implicitWidth + root.iconSpace
        implicitHeight: Math.max(caption.implicitHeight,root.symbol ? 18 : 0)
        Row {
            width: Math.min(parent.width,caption.implicitWidth+root.iconSpace)
            anchors.centerIn: parent
            spacing: root.symbol && root.text ? 6 : 0
            Glyph {
                visible: !!root.symbol
                anchors.verticalCenter: parent.verticalCenter
                width: 17; height: 17
                name: root.symbol
                ink: caption.color
            }
            Text {
                id: caption
                visible: !!root.text
                width: Math.max(0,parent.width-root.iconSpace)
                anchors.verticalCenter: parent.verticalCenter
                text: root.text
                font.pixelSize: Math.round(14 * Theme.scale)
                font.weight: Font.DemiBold
                color: root.accent ? "#ffffff" : root.danger ? Theme.alert : Theme.ink
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }
        }
    }
    background: Rectangle {
        radius: 12
        color: root.accent ? (root.down ? "#1741a9" : root.hovered ? "#1e51ce" : Theme.main)
            : root.down ? Theme.rule : root.hovered ? Theme.tint : root.quiet ? "transparent" : Theme.side
        border.width: root.visualFocus ? 2 : 0
        border.color: Theme.blue
        Behavior on color { enabled: Hub.cfg.motion; ColorAnimation { duration: 90 } }
    }
}
