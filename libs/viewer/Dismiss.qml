import QtQuick
Transition {
    enabled: Motion.enabled
    ParallelAnimation {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 95; easing.type: Easing.InCubic }
        NumberAnimation { property: "scale"; from: 1; to: 0.98; duration: 100; easing.type: Easing.InCubic }
    }
}
