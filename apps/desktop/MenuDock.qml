import QtQuick

Rectangle {
    id: dock
    required property int current
    required property int cornerRadius
    signal navigate(int page)
    implicitHeight: 68
    bottomLeftRadius: cornerRadius
    bottomRightRadius: cornerRadius
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.chromeTop }
        GradientStop { position: 1; color: Theme.chromeBase }
    }
    Rectangle { width: parent.width; height: 1; color: Theme.rule }
    MenuStrip {
        anchors.centerIn: parent
        width: Math.min(parent.width-14,1140)
        height: parent.height-4
        compact: true
        current: dock.current
        onNavigate: page => dock.navigate(page)
    }
}
