import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

RowLayout {
    id: title
    required property string icon
    required property string text
    property bool small: false
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    spacing: small ? 8 : 12
    Image {
        source: "icons/" + title.icon + ".svg"
        sourceSize: Qt.size(128,128)
        Layout.preferredWidth: title.small ? 34 : 44
        Layout.preferredHeight: Layout.preferredWidth
    }
    Label {
        text: title.text
        font.pixelSize: title.small ? Math.round(21*Theme.scale) : Theme.titleSize
        font.weight: Font.Bold
        color: Theme.ink
        elide: Text.ElideRight
        Layout.fillWidth: true
        Layout.minimumWidth: 0
    }
}
