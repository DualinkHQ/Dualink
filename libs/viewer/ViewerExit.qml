import QtQuick

Item {
    id: layer
    required property int language
    function t(en: string, ja: string): string { return I18n.text(language,en,ja) }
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
        text: layer.t("Return   Esc","元に戻す   Esc")
        hint: layer.t("Esc or F11","Esc または F11")
        dark: true
        focusPolicy: Qt.TabFocus
        onClicked: layer.leave()
    }
}
