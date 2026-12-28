import QtQuick
import Dualink.Viewer

VButton {
    property bool danger: false
    property bool quiet: false
    dark: Theme.dark
    subtle: quiet
    textColor: primary ? "white" : danger ? Theme.alert : Theme.ink
    font.pixelSize: Math.round(14 * Theme.scale)
    horizontalPadding: 15
    verticalPadding: 10
    implicitWidth: contentItem.implicitWidth + horizontalPadding * 2
    implicitHeight: contentItem.implicitHeight + verticalPadding * 2
}
