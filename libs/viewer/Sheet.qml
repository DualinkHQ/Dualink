import QtQuick

Rectangle {
    id: sheet
    required property bool dark
    radius: 20
    border.color: dark ? "#4a6485" : "#a1b8c9"
    gradient: Gradient {
        GradientStop { position: 0; color: sheet.dark ? "#243c57" : "#ffffff" }
        GradientStop { position: 0.22; color: sheet.dark ? "#1b304a" : "#f8fcff" }
        GradientStop { position: 1; color: sheet.dark ? "#17273d" : "#eaf2f8" }
    }
    Rectangle {
        anchors.fill: parent
        anchors.topMargin: 4
        anchors.bottomMargin: -5
        z: -1
        radius: sheet.radius
        color: "#380b284d"
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: sheet.radius-2
        border.color: sheet.dark ? "#20ffffff" : "#ffffff"
        color: "transparent"
    }
}
