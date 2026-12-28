import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ScrollView {
    id: root
    required property string heading
    required property string icon
    property int maxWidth: 1040
    readonly property bool shortPage: height < 535
    property string subheading
    default property alias body: content.data
    implicitWidth: 0
    implicitHeight: 0
    clip: true
    contentWidth: availableWidth
    contentHeight: content.implicitHeight + (shortPage ? 28 : 48)
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ScrollBar.vertical.policy: contentHeight > availableHeight ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged(): void {
            if (!root.activeFocus || root.contentHeight <= root.availableHeight) return
            const item = root.Window.window.activeFocusItem
            if (!item || item === root || item.height >= root.availableHeight) return
            const top = item.mapToItem(content, 0, 0).y + content.y
            const view = root.contentItem as Flickable
            if (!view) return
            if (top < view.contentY)
                view.contentY = Math.max(0, top - 10)
            else if (top + item.height > view.contentY + root.availableHeight)
                view.contentY = Math.min(root.contentHeight - root.availableHeight, top + item.height + 10 - root.availableHeight)
        }
    }
    ColumnLayout {
        id: content
        y: root.shortPage ? 14 : 24
        x: (root.availableWidth - width) / 2
        width: Math.min(root.availableWidth - (root.width < 900 ? 42 : 72), root.maxWidth)
        spacing: root.shortPage ? 9 : 13
        PageTitle {
            text: root.heading
            icon: root.icon
            small: root.shortPage
        }
        Label {
            visible: text.length > 0
            Layout.fillWidth: true
            Layout.bottomMargin: root.shortPage ? 2 : 6
            text: root.subheading
            color: Theme.dim
            wrapMode: Text.Wrap
            lineHeight: 1.24
        }
    }
}
