import QtQuick

Item {
    id: layer
    required property bool japanese
    signal leave()

    function reveal(): void {
        if (visible)
            hideAfter.restart()
    }
    onVisibleChanged: if (visible) reveal()
    Component.onCompleted: reveal()
    Timer { id: hideAfter; interval: 2600 }
    HoverHandler {
        onPointChanged: layer.reveal()
        onHoveredChanged: if (hovered) layer.reveal()
    }
    VButton {
        id: returnButton
        symbol: "minimize"
        objectName: "returnViewer"
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        visible: hideAfter.running || hovered || visualFocus
        text: layer.japanese ? "元に戻す   Esc" : "Return   Esc"
        hint: layer.japanese ? "Esc または F11" : "Esc or F11"
        dark: true
        focusPolicy: Qt.TabFocus
        onClicked: layer.leave()
    }
}
