pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Popup {
    id: picker

    property bool dark: false
    property bool japanese: false
    property bool motion: true
    signal picked(color value)

    readonly property color ink: dark ? "#f3f5fa" : "#162132"
    readonly property color muted: dark ? "#a6afc2" : "#5e697a"
    readonly property color rule: dark ? "#3a4250" : "#dce2eb"
    readonly property color blue: dark ? "#90b7ff" : "#245bdb"
    property color original: "#295fdf"
    property real hue: 0
    property real saturation: 1
    property real brightness: 1
    readonly property color preview: Qt.hsva(hue, saturation, brightness, 1)
    readonly property bool validHex: /^#?[a-fA-F0-9]{6}$/.test(hex.text.trim())

    function choose(initial: color): void {
        original = initial
        hue = 0
        setColor(initial)
        open()
    }
    function setColor(c: color): void {
        if (c.hsvHue >= 0) hue = c.hsvHue
        saturation = c.hsvSaturation
        brightness = c.hsvValue
        refreshHex()
    }
    function refreshHex(): void {
        hex.text = preview.toString().toUpperCase()
    }
    function commit(): void {
        if (!validHex) {
            hex.forceActiveFocus()
            hex.selectAll()
            return
        }
        picked(preview)
        close()
    }
    function clamp(n: real): real { return Math.max(0, Math.min(n, 1)) }
    function t(en: string, ja: string): string { return japanese ? ja : en }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(414, (parent ? parent.width : 446) - 32)
    height: Math.min(452, (parent ? parent.height : 484) - 32)
    padding: 22
    modal: true
    popupType: Popup.Item
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: plane.forceActiveFocus(Qt.OtherFocusReason)
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: picker.dark ? "#76000000" : "#45101b32" }
    background: Rectangle {
        radius: 14
        color: picker.dark ? "#1c2029" : "#ffffff"
        border.color: picker.rule
    }
    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: picker.motion ? 120 : 0 }
        NumberAnimation { property: "scale"; from: 0.975; to: 1; duration: picker.motion ? 150 : 0; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: picker.motion ? 90 : 0 }
    }

    contentItem: ColumnLayout {
        spacing: 13
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: picker.t("Custom color", "色を選ぶ")
                color: picker.ink
                font.pixelSize: 19
                font.weight: Font.DemiBold
            }
            Button {
                id: dismiss
                implicitWidth: 32
                implicitHeight: 32
                hoverEnabled: true
                Accessible.name: picker.t("Close", "閉じる")
                contentItem: Glyph { name: "x"; ink: picker.muted }
                background: Rectangle {
                    radius: 8
                    color: dismiss.hovered || dismiss.down ? picker.rule : "transparent"
                    border.width: dismiss.visualFocus ? 2 : 0
                    border.color: picker.blue
                }
                onClicked: picker.close()
            }
        }

        Control {
            id: plane
            objectName: "finishPlane"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 72
            focusPolicy: Qt.StrongFocus
            Accessible.role: Accessible.Slider
            Accessible.name: picker.t("Hue and saturation", "色相と彩度")
            Accessible.description: readings.text
            function point(px: real, py: real): void {
                picker.hue = picker.clamp(px / width)
                picker.saturation = picker.clamp(1 - py / height)
                picker.refreshHex()
            }
            Keys.onPressed: event => {
                const step = event.modifiers & Qt.ShiftModifier ? 10 : 1
                if (event.key === Qt.Key_Left || event.key === Qt.Key_Right)
                    picker.hue = picker.clamp(picker.hue + (event.key === Qt.Key_Right ? step : -step) / 360)
                else if (event.key === Qt.Key_Up || event.key === Qt.Key_Down)
                    picker.saturation = picker.clamp(picker.saturation + (event.key === Qt.Key_Up ? step : -step) / 100)
                else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    picker.commit()
                    event.accepted = true
                    return
                } else return
                picker.refreshHex()
                event.accepted = true
            }
            background: Rectangle {
                radius: 10
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#ff0000" }
                    GradientStop { position: 1 / 6; color: "#ffff00" }
                    GradientStop { position: 2 / 6; color: "#00ff00" }
                    GradientStop { position: 3 / 6; color: "#00ffff" }
                    GradientStop { position: 4 / 6; color: "#0000ff" }
                    GradientStop { position: 5 / 6; color: "#ff00ff" }
                    GradientStop { position: 1; color: "#ff0000" }
                }
                Rectangle {
                    anchors.fill: parent
                    radius: parent.radius
                    gradient: Gradient {
                        GradientStop { position: 0; color: "#00ffffff" }
                        GradientStop { position: 1; color: "#ffffff" }
                    }
                    border.width: 1
                    border.color: "#20162132"
                }
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -3
                    radius: 13
                    color: "transparent"
                    border.color: picker.blue
                    border.width: plane.visualFocus ? 2 : 0
                }
            }
            Rectangle {
                x: picker.hue * plane.width - width / 2
                y: (1 - picker.saturation) * plane.height - height / 2
                width: 19
                height: 19
                radius: 10
                color: Qt.hsva(picker.hue, picker.saturation, 1, 1)
                border.width: 3
                border.color: "white"
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -1
                    radius: 11
                    color: "transparent"
                    border.color: "#80000000"
                }
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.CrossCursor
                preventStealing: true
                onPressed: mouse => {
                    plane.forceActiveFocus(Qt.MouseFocusReason)
                    plane.point(mouse.x,mouse.y)
                }
                onPositionChanged: mouse => { if (pressed) plane.point(mouse.x,mouse.y) }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                id: readings
                color: picker.muted
                font.pixelSize: 13
                text: picker.t("Hue ", "色相 ") + Math.round(picker.hue * 360) + "°    "
                      + picker.t("Saturation ", "彩度 ") + Math.round(picker.saturation * 100) + "%"
            }
            Item { Layout.fillWidth: true }
            Label {
                color: picker.ink
                font.pixelSize: 13
                text: picker.t("Brightness ", "明度 ") + Math.round(picker.brightness * 100) + "%"
            }
        }
        Slider {
            id: light
            objectName: "finishBrightness"
            Layout.fillWidth: true
            Layout.preferredHeight: 22
            leftPadding: 0
            rightPadding: 0
            from: 0
            to: 1
            value: picker.brightness
            stepSize: 0.01
            Accessible.name: picker.t("Brightness", "明度")
            onMoved: {
                picker.brightness = value
                picker.refreshHex()
            }
            background: Rectangle {
                x: light.leftPadding
                y: (light.height - height) / 2
                width: light.availableWidth
                height: 14
                radius: 7
                border.color: "#30162132"
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#000000" }
                    GradientStop { position: 1; color: Qt.hsva(picker.hue, picker.saturation, 1, 1) }
                }
            }
            handle: Rectangle {
                implicitWidth: 20
                implicitHeight: 20
                x: light.visualPosition * (light.availableWidth - width)
                y: (light.height - height) / 2
                radius: 10
                color: picker.preview
                border.width: 3
                border.color: "white"
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -1
                    radius: 12
                    color: "transparent"
                    border.width: light.visualFocus ? 2 : 1
                    border.color: light.visualFocus ? picker.blue : "#80000000"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Button {
                id: revert
                objectName: "finishOriginal"
                implicitHeight: 38
                implicitWidth: 54
                Accessible.name: picker.t("Restore original color", "元の色に戻す")
                hoverEnabled: true
                background: Rectangle {
                    radius: 8
                    color: picker.original
                    border.width: revert.visualFocus || revert.hovered ? 2 : 1
                    border.color: revert.visualFocus || revert.hovered ? picker.blue : "#40000000"
                }
                onClicked: picker.setColor(picker.original)
            }
            Glyph { name: "chevron-right"; ink: picker.muted; Layout.preferredWidth: 15; Layout.preferredHeight: 15 }
            Rectangle {
                Layout.preferredHeight: 38
                Layout.preferredWidth: 54
                radius: 8
                color: picker.preview
                border.color: "#40000000"
            }
            Item { Layout.fillWidth: true }
            Label { text: "HEX"; color: picker.muted; font.pixelSize: 12; font.weight: Font.DemiBold }
            RoundedField {
                id: hex
                objectName: "finishHex"
                Layout.preferredWidth: 118
                Layout.minimumWidth: 88
                Layout.preferredHeight: 38
                dark: picker.dark
                invalid: !picker.validHex
                maximumLength: 7
                placeholderText: "#295FDF"
                horizontalAlignment: TextInput.AlignHCenter
                Accessible.name: picker.t("Hex color", "カラーコード")
                onTextEdited: {
                    let s = text.trim()
                    if (!/^#?[a-fA-F0-9]{6}$/.test(s)) return
                    const c = Qt.color(s.startsWith("#") ? s : "#" + s)
                    if (c.hsvHue >= 0) picker.hue = c.hsvHue
                    picker.saturation = c.hsvSaturation
                    picker.brightness = c.hsvValue
                }
                onAccepted: picker.commit()
            }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: picker.rule }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Item { Layout.fillWidth: true }
            VButton {
                dark: picker.dark
                text: picker.t("Cancel","キャンセル")
                onClicked: picker.close()
            }
            VButton {
                objectName: "finishAccept"
                dark: picker.dark
                primary: true
                enabled: picker.validHex
                Layout.minimumWidth: 92
                text: picker.t("Apply","適用")
                onClicked: picker.commit()
            }
        }
    }
}
