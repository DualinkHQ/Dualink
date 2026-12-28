import QtQuick
Transition {
    enabled: Motion.enabled
    ParallelAnimation {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 138; easing.type: Easing.OutCubic }
        NumberAnimation { property: "scale"; from: 0.964; to: 1; duration: 176; easing.type: Easing.OutCubic }
    }
}
