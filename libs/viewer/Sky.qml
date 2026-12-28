pragma ComponentBehavior: Bound
import QtQuick

Rectangle {
    id: sky
    required property bool dark
    readonly property bool drifting: Motion.enabled && visible && Window.visibility !== Window.Minimized && Window.visibility !== Window.Hidden
    clip: true
    gradient: Gradient {
        GradientStop { position: 0; color: sky.dark ? "#102946" : "#64b5ed" }
        GradientStop { position: 0.62; color: sky.dark ? "#15527e" : "#a1ddf4" }
        GradientStop { position: 1; color: sky.dark ? "#124368" : "#e2f7ff" }
    }

    // The two layers slide independently. Animate their transforms without
    // re-rasterizing the vector artwork or updating the 3D preview.
    Image {
        width: sky.width * 1.09
        height: sky.height * 1.08
        x: -sky.width * .045
        y: -sky.height * .04
        fillMode: width < height ? Image.PreserveAspectCrop : Image.Stretch
        source: "air.svg"
        sourceSize: Qt.size(2048, 840)
        opacity: sky.dark ? 0.37 : .83
        SequentialAnimation on x {
            running: sky.drifting
            loops: Animation.Infinite
            XAnimator { from: -sky.width*.085; to: 0; duration: 12500; easing.type: Easing.InOutSine }
            XAnimator { from: 0; to: -sky.width*.085; duration: 12500; easing.type: Easing.InOutSine }
        }
        SequentialAnimation on y {
            running: sky.drifting
            loops: Animation.Infinite
            YAnimator { from: 0; to: -sky.height*.075; duration: 8200; easing.type: Easing.InOutSine }
            YAnimator { from: -sky.height*.075; to: 0; duration: 8200; easing.type: Easing.InOutSine }
        }
    }
    Item {
        id: clouds
        width: sky.width * 2
        height: sky.height * .50
        y: sky.height - height
        opacity: sky.dark ? .18 : .45
        Repeater {
            model: 2
            Image {
                required property int index
                x: index * width
                width: clouds.width / 2
                height: clouds.height
                source: "clouds.svg"
                sourceSize: Qt.size(1600,320)
            }
        }
        XAnimator on x {
            running: sky.drifting
            loops: Animation.Infinite
            from: 0; to: -sky.width
            duration: 72000
        }
    }
}
