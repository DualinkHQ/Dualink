pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ComboBox {
    id: control
    property bool dark: palette.base.hslLightness < 0.48
    readonly property color ink: dark ? "#f3f6fc" : "#182339"
    readonly property color accent: dark ? "#a2c6ff" : "#174ec2"
    readonly property color stroke: dark ? "#404a5e" : "#d3dbe8"
    readonly property color sheet: dark ? "#202631" : "#ffffff"
    implicitWidth: 185
    implicitHeight: Math.max(40,caption.implicitHeight+14)
    leftPadding: 14
    rightPadding: 40
    hoverEnabled: true
    opacity: enabled ? 1 : 0.56
    background: Rectangle {
        radius: Math.min(13,height/2)
        color: control.hovered ? (control.dark ? "#293140" : "#f0f4fc") : control.dark ? "#1e2530" : "#f7f9fc"
        border.width: control.popup.visible || control.visualFocus ? 2 : 1
        border.color: control.popup.visible || control.visualFocus ? (control.dark ? "#88b3ff" : "#3669dc") : control.stroke
        Behavior on color { enabled: Motion.enabled; ColorAnimation { duration: 90 } }
    }
    contentItem: Text {
        id: caption
        text: control.displayText
        textFormat: Text.PlainText
        font: control.font
        color: control.ink
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Glyph {
        width: 18; height: 18
        x: control.width-width-13; y: (control.height-height)/2
        name: "chevron-down"
        ink: control.popup.visible ? control.accent : control.dark ? "#c5d1e6" : "#41546b"
        rotation: control.popup.visible ? 180 : 0
        Behavior on rotation { enabled: Motion.enabled; NumberAnimation { duration: 155; easing.type: Easing.OutCubic } }
    }
    ToolTip.visible: hovered && caption.truncated && !popup.visible
    ToolTip.text: displayText
    ToolTip.delay: 440
    delegate: ItemDelegate {
        id: entry
        required property int index
        width: list.width
        height: Math.max(39, nameLabel.implicitHeight+15)
        padding: 0
        leftPadding: 11; rightPadding: 12
        hoverEnabled: true
        readonly property bool chosen: entry.index === control.currentIndex
        readonly property bool hot: entry.hovered || entry.index === control.highlightedIndex
        text: control.textAt(entry.index)
        highlighted: hot
        background: Rectangle {
            radius: 9
            color: entry.hot ? (control.dark ? "#36455c" : "#e8eef8")
                  : entry.chosen ? (control.dark ? "#283c5c" : "#e1ecff") : "transparent"
        }
        contentItem: RowLayout {
            spacing: 8
            Text {
                id: nameLabel
                Layout.fillWidth: true
                text: entry.text
                textFormat: Text.PlainText
                color: entry.chosen && !entry.hot ? control.accent : control.ink
                font.pixelSize: control.font.pixelSize
                font.weight: entry.chosen ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }
            Glyph {
                name: "check"
                Layout.preferredWidth: 17; Layout.preferredHeight: 17
                opacity: entry.chosen ? 1 : 0
                ink: control.accent
            }
        }
        ToolTip.visible: hovered && nameLabel.truncated
        ToolTip.text: text
        ToolTip.delay: 400
    }
    popup: Popup {
        id: popupBox
        popupType: Popup.Item
        y: control.height+6
        width: Math.max(150,control.width)
        margins: 10
        padding: 6
        implicitHeight: Math.min(list.contentHeight+12,338,(control.Window.height || 580)-30)
        transformOrigin: Item.Top
        enter: Reveal {}
        exit: Dismiss {}
        onAboutToShow: {
            opacity=1
            scale=1
            control.forceActiveFocus(Qt.PopupFocusReason)
        }
        onOpened: list.positionViewAtIndex(control.currentIndex,ListView.Contain)
        background: Rectangle {
            radius: 15
            color: control.sheet
            border.color: control.stroke
            Rectangle {
                z: -1
                anchors.fill: parent
                anchors.margins: -3
                radius: 18; color: "#10122240"
            }
        }
        contentItem: ListView {
            id: list
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            spacing: 2
            model: popupBox.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            ScrollBar.vertical: ScrollBar { policy: list.contentHeight>list.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }
        }
    }
}
