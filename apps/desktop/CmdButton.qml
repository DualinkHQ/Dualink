import QtQuick
import QtQuick.Controls.Basic

Button {
    id: root
    property bool accent: false
    property bool danger: false
    property bool quiet: false
    horizontalPadding: 15
    verticalPadding: 9
    focusPolicy: Qt.StrongFocus
    opacity: enabled ? 1 : 0.45
    contentItem: Text {
        text: root.text
        font.pixelSize: Math.round(14 * Theme.scale)
        font.weight: Font.DemiBold
        color: root.accent ? "#ffffff" : root.danger ? Theme.alert : Theme.ink
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        textFormat: Text.PlainText
    }
    background: Rectangle {
        radius: 8
        color: root.accent ? (root.down ? "#1741a9" : root.hovered ? "#1e51ce" : Theme.main)
            : root.down ? Theme.rule : root.hovered ? Theme.tint : root.quiet ? "transparent" : Theme.side
        border.width: root.visualFocus ? 2 : 0
        border.color: Theme.blue
        Behavior on color { enabled: Hub.cfg.motion; ColorAnimation { duration: 90 } }
    }
}
