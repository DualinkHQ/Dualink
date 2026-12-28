pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ComboBox {
    id: control
    // A translated list is a new model. Restore the saved logical choice
    // after ComboBox has reset its current row, without reactivating it.
    property int savedIndex: -1
    function restoreIndex(): void {
        if (savedIndex >= 0 && savedIndex < count) currentIndex = savedIndex
    }
    onSavedIndexChanged: restoreIndex()
    onModelChanged: if (savedIndex >= 0) Qt.callLater(restoreIndex)
    Component.onCompleted: restoreIndex()
    property bool dark: palette.base.hslLightness < 0.48
    readonly property color ink: dark ? "#f3f6fc" : "#182339"
    readonly property color accent: dark ? "#65f5d4" : "#007b69"
    implicitWidth: 185
    implicitHeight: Math.max(40,caption.implicitHeight+14)
    leftPadding: 14
    rightPadding: 43
    hoverEnabled: true
    opacity: enabled ? 1 : 0.56
    background: KeySurface {
        dark: control.dark
        hot: control.hovered
        pressed: control.down
        focused: control.visualFocus || control.popup.visible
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
    indicator: Rectangle {
        width: 27; height: 26; radius: 9
        x: control.width - width - 8
        y: Math.round((control.height-height)/2) + (control.down ? 1 : -1)
        color: control.dark ? "#152b42" : "#fcfeff"
        border.color: control.popup.visible ? control.accent : control.dark ? "#63809c" : "#b0c6d3"
        Glyph {
            anchors.centerIn: parent
            width: 18; height: 18
            name: "chevron-down"
            ink: control.popup.visible ? control.accent : control.dark ? "#9ce5fe" : "#006b9c"
            rotation: control.popup.visible ? 180 : 0
            Behavior on rotation { enabled: Motion.enabled; NumberAnimation { duration: 145; easing.type: Easing.OutCubic } }
        }
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    ToolTip.visible: hovered && caption.truncated && !popup.visible
    ToolTip.text: displayText
    ToolTip.delay: 440
    delegate: ItemDelegate {
        id: entry
        required property int index
        width: list.width - (list.contentHeight > list.height ? 10 : 0)
        height: Math.max(40, nameLabel.implicitHeight+16)
        padding: 0
        leftPadding: 11; rightPadding: 12
        hoverEnabled: true
        readonly property bool chosen: entry.index === control.currentIndex
        readonly property bool hot: entry.hovered || entry.index === control.highlightedIndex
        text: control.textAt(entry.index)
        highlighted: hot
        background: KeySurface {
            dark: control.dark
            primary: entry.chosen
            accent: "#007e73"
            hot: entry.hot
            pressed: entry.down
            focused: entry.visualFocus
            subtle: !entry.chosen
            radius: 11
        }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        contentItem: RowLayout {
            spacing: 8
            Text {
                id: nameLabel
                Layout.fillWidth: true
                text: entry.text
                textFormat: Text.PlainText
                color: entry.chosen ? "white" : control.ink
                font.pixelSize: control.font.pixelSize
                font.weight: entry.chosen ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }
            Rectangle {
                radius: 10
                Layout.preferredWidth: 20; Layout.preferredHeight: 20
                opacity: entry.chosen ? 1 : 0
                color: "#edfff8"
                Glyph {
                    anchors.centerIn: parent
                    width: 16; height: 16
                    name: "check"; ink: "#00725c"
                }
            }
        }
        ToolTip.visible: hovered && nameLabel.truncated
        ToolTip.text: text
        ToolTip.delay: 400
    }
    popup: Popup {
        id: popupBox
        popupType: Popup.Item
        y: control.height+5
        width: Math.max(150,control.width)
        margins: 10
        padding: 7
        implicitHeight: Math.min(list.contentHeight+2*padding,338,(control.Window.height || 580)-30)
        transformOrigin: Item.Top
        enter: Reveal {}
        exit: Dismiss {}
        onAboutToShow: {
            opacity=1
            scale=1
            control.forceActiveFocus(Qt.PopupFocusReason)
        }
        onOpened: list.positionViewAtIndex(control.currentIndex,ListView.Contain)
        background: Sheet {
            radius: 16
            dark: control.dark
            border.color: control.dark ? "#6493ac" : "#87a9bc"
        }
        contentItem: ListView {
            id: list
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            spacing: 2
            model: popupBox.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            ScrollBar.vertical: ScrollBar { policy: list.contentHeight>list.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
        }
    }
}
