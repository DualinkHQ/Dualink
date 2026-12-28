import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

RowLayout {
    property alias text: title.text
    Layout.fillWidth: true
    Layout.topMargin: 7
    spacing: 10
    Rectangle { implicitWidth: 5; implicitHeight: 19; radius: 3; color: Theme.cursor }
    Label { id: title; color: Theme.ink; font.weight: Font.Bold; font.pixelSize: Math.round(18 * Theme.scale) }
    Rectangle { Layout.fillWidth: true; color: Theme.rule; implicitHeight: 1 }
}
