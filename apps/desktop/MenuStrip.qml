pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Dualink.Viewer

FocusScope {
    id: strip
    required property bool compact
    required property int current
    signal navigate(int page)
    readonly property int first: compact ? 0 : 1
    readonly property int count: 7 - first
    readonly property real cell: width / count
    readonly property int labelSize: Math.round(Math.min(cell / (Theme.language === 1 ? 7.1 : 8.05),
                                                          (compact ? 13 : 15) * Theme.scale))
    readonly property int tileSize: Math.max(48,Math.min(cell - 30, height - labelSize - 42, 140))
    property int selected: 1
    function moveTo(index: int): void {
        const item = entries.itemAt((index + count) % count)
        if (item) item.forceActiveFocus(Qt.TabFocusReason)
    }
    Repeater {
        id: entries
        model: strip.count
        delegate: Button {
            id: tile
            required property int index
            readonly property int page: index + strip.first
            readonly property bool chosen: strip.compact ? page === strip.current : page === strip.selected
            readonly property int edge: strip.compact ? Math.min(36,strip.height - strip.labelSize - 15) : strip.tileSize
            objectName: (strip.compact ? "dock" : "menu") + page
            x: Math.round(index * strip.cell)
            width: Math.round(strip.cell)
            height: strip.height
            padding: 0
            text: Theme.pageNames[page]
            Accessible.name: text
            Accessible.selectable: true
            Accessible.selected: chosen
            hoverEnabled: true
            onHoveredChanged: if (hovered && strip.visible && !strip.compact) {
                strip.selected = page
                if (strip.activeFocus) tile.forceActiveFocus(Qt.MouseFocusReason)
            }
            onActiveFocusChanged: if (activeFocus) strip.selected = page
            onClicked: {
                strip.selected = page
                strip.navigate(page)
            }
            Keys.onLeftPressed: strip.moveTo(index-1)
            Keys.onRightPressed: strip.moveTo(index+1)
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                    strip.moveTo(event.key === Qt.Key_Home ? 0 : strip.count-1)
                    event.accepted = true
                }
            }
            Keys.onReturnPressed: click()
            Keys.onEnterPressed: click()
            HoverHandler { cursorShape: Qt.PointingHandCursor }
            background: Rectangle {
                visible: strip.compact
                anchors.fill: parent
                anchors.margins: 3
                radius: 13
                color: tile.chosen ? (Theme.dark ? "#174e55" : "#ddfffa")
                     : tile.hovered || tile.visualFocus ? Theme.tint : "transparent"
                border.color: tile.visualFocus ? Theme.blue : tile.chosen ? Theme.cursor : "transparent"
                border.width: 2
            }
            contentItem: Item {
                Column {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: strip.compact ? 0 : 1
                    spacing: strip.compact ? 0 : 13
                    Item {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: tile.edge; height: width
                        scale: tile.down ? 0.93 : tile.hovered || tile.visualFocus ? 1.045 : 1
                        Behavior on scale {
                            enabled: Motion.enabled
                            NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                        }
                        Rectangle {
                            visible: !strip.compact
                            anchors.fill: parent
                            anchors.topMargin: 4
                            anchors.bottomMargin: -4
                            radius: tile.edge * .226
                            color: Theme.dark ? "#0c1928" : "#9eb4c2"
                            Rectangle {
                                anchors.fill: parent; anchors.margins: -3
                                anchors.topMargin: 3
                                z: -1
                                radius: parent.radius+2
                                color: "#22102848"
                            }
                        }
                        Rectangle {
                            visible: !strip.compact
                            anchors.fill: parent
                            radius: tile.edge * .226
                            border.color: Theme.dark ? "#c0d7ed" : "#a9beca"
                            gradient: Gradient {
                                GradientStop { position: 0; color: "#ffffff" }
                                GradientStop { position: .45; color: "#fbfeff" }
                                GradientStop { position: 1; color: "#d0dfe9" }
                            }
                            Rectangle {
                                anchors.fill: parent; anchors.margins: 3
                                radius: parent.radius-3
                                border.width: 2
                                border.color: "#daffffff"
                                color: "transparent"
                            }
                        }
                        Image {
                            anchors.centerIn: parent
                            source: "icons/" + Theme.pageIcons[tile.page] + ".svg"
                            width: strip.compact ? tile.edge : Math.round(tile.edge * .81)
                            height: width
                            sourceSize: Qt.size(256,256)
                            mipmap: true
                        }
                        Image {
                            visible: !strip.compact && (tile.chosen || tile.visualFocus)
                            anchors.fill: parent
                            anchors.margins: tile.edge < 90 ? -9 : -12
                            source: "icons/cursor.svg"
                            sourceSize: Qt.size(288,288)
                        }
                    }
                    Label {
                        width: strip.cell - 4
                        text: tile.text
                        color: tile.visualFocus || tile.chosen ? Theme.green : Theme.ink
                        font.pixelSize: strip.labelSize
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }
        }
    }
}
