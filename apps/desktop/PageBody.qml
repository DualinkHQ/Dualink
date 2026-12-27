import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ScrollView {
    id: root
    required property string heading
    property string subheading
    default property alias body: content.data
    clip: true
    contentWidth: availableWidth
    contentHeight: content.implicitHeight + 66
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ColumnLayout {
        id: content
        y: 32
        x: (root.availableWidth - width) / 2
        width: Math.min(root.availableWidth - (root.width < 800 ? 50 : 86), 920)
        spacing: 15
        Label {
            Layout.fillWidth: true
            text: root.heading
            font.pixelSize: Math.round(27*Theme.scale)
            font.weight: Font.DemiBold
            color: Theme.ink
        }
        Label {
            visible: text.length > 0
            Layout.fillWidth: true
            Layout.bottomMargin: 10
            text: root.subheading
            color: Theme.dim
            wrapMode: Text.Wrap
            lineHeight: 1.24
        }
    }
}
