import QtQuick

// Two layers keep the lower lip in place when the key is pressed.
Rectangle {
    id: key
    required property bool dark
    required property bool hot
    required property bool pressed
    required property bool focused
    property bool primary: false
    property bool subtle: false
    property color accent: "#0079c2"
    readonly property bool raised: !subtle || hot || pressed || focused
    readonly property color face: primary ? accent : hot ? (dark ? "#245571" : "#c6f6fc")
                                                      : (dark ? "#304661" : "#e1eaf1")
    visible: raised
    radius: Math.min(12, height / 2)
    color: primary ? Qt.darker(accent,1.45) : dark ? "#08192d" : "#93a9ba"
    Rectangle {
        anchors.fill: parent
        anchors.topMargin: key.pressed ? 2 : 0
        anchors.bottomMargin: key.pressed ? 0 : 2
        radius: key.radius
        border.color: key.focused ? (key.dark ? "#6bffe4" : "#00776b")
                     : key.primary ? Qt.darker(key.face,1.18) : key.hot ? "#19afbd"
                     : key.dark ? "#4c6883" : "#abc1ce"
        border.width: key.focused ? 2 : 1
        gradient: Gradient {
            GradientStop { position: 0; color: key.pressed ? Qt.darker(key.face,1.12) :
                    key.primary ? Qt.lighter(key.face,key.hot ? 1.48 : 1.37) : key.dark ? "#495f79" : "white" }
            GradientStop { position: .49; color: key.pressed ? key.face :
                    key.primary ? Qt.lighter(key.face,key.hot ? 1.16 : 1.05) : key.dark ? key.face : Qt.lighter(key.face,1.08) }
            GradientStop { position: .51; color: key.pressed ? key.face :
                    key.primary ? Qt.darker(key.face,key.hot ? 1 : 1.09) : key.face }
            GradientStop { position: 1; color: key.primary ? Qt.lighter(key.face,key.hot ? 1.15 : 1.04) : key.face }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: 1
            radius: parent.radius-1
            color: "transparent"
            border.color: key.dark || key.primary ? "#36ffffff" : "#dcffffff"
            visible: !key.focused && !key.pressed
        }
    }
}
