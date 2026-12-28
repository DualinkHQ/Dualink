import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property string symbol
    readonly property int iconSpace: symbol.length ? (text.length ? 23 : 17) : 0

    property bool dark: false
    property bool primary: false
    property bool subtle: false
    property color accent: "#295fdf"
    property string hint: ""

    implicitWidth: Math.max(34, caption.implicitWidth + control.iconSpace + 22)
    implicitHeight: Math.max(34, caption.implicitHeight + 13)
    hoverEnabled: true
    opacity: enabled ? 1 : 0.46
    ToolTip.visible: hint.length > 0 && hovered
    ToolTip.text: hint
    ToolTip.delay: 500
    contentItem: Item {
        implicitWidth: caption.implicitWidth + control.iconSpace
        implicitHeight: Math.max(caption.implicitHeight,control.symbol ? 18 : 0)
        Row {
            width: Math.min(parent.width,caption.implicitWidth+control.iconSpace)
            anchors.centerIn: parent
            spacing: control.symbol && control.text ? 6 : 0
            Glyph {
                visible: !!control.symbol
                anchors.verticalCenter: parent.verticalCenter
                width: 17; height: 17
                name: control.symbol
                ink: caption.color
            }
            Text {
                id: caption
                visible: !!control.text
                width: Math.max(0,parent.width-control.iconSpace)
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                textFormat: Text.PlainText
                font.pixelSize: control.font.pixelSize
                color: control.primary ? "white" : control.dark ? "#e7ebf3" : "#253046"
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
    }
    background: Rectangle {
        radius: 11
        color: control.primary ? (control.down ? Qt.darker(control.accent, 1.15) : control.accent)
              : control.down || control.hovered ? (control.dark ? "#374255" : "#e3eaf9")
              : control.subtle ? "transparent" : control.dark ? "#292f3c" : "#f0f3f8"
        border.width: control.visualFocus ? 2 : 0
        border.color: control.primary ? "#b0d9ff" : "#6094fb"
    }
}
