import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ColumnLayout {
    property alias text: title.text
    Layout.fillWidth: true
    Layout.topMargin: 7
    spacing: 13
    Rectangle { Layout.fillWidth: true; color: Theme.rule; implicitHeight: 1 }
    Label { id: title; color: Theme.ink; font.weight: Font.DemiBold; font.pixelSize: Math.round(17 * Theme.scale) }
}
