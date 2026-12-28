import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property string symbol
    readonly property int iconSpace: symbol.length ? (text.length ? 23 : 17) : 0

    property bool dark: false
    property bool primary: false
    property bool subtle: false
    property color accent: "#0075b9"
    property color textColor: primary ? "white" : dark ? "#f2faff" : "#1a3950"
    property string hint: ""

    implicitWidth: Math.max(34, caption.implicitWidth + control.iconSpace + 22)
    implicitHeight: Math.max(34, caption.implicitHeight + 13)
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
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
            anchors.verticalCenterOffset: control.down ? 1 : -1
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
                color: control.textColor
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
    }
    background: KeySurface {
        dark: control.dark
        primary: control.primary
        accent: control.accent
        subtle: control.subtle
        hot: control.hovered
        pressed: control.down
        focused: control.visualFocus
    }
}
