pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

Item {
    id: controller

    signal configureDevice()
    property int selected: 0
    readonly property bool compact: width < 800 || height < 580
    readonly property bool tight: width < 740 || Theme.scale > 1.15
    readonly property int margin: compact ? 18 : 36
    readonly property int gap: compact ? 18 : 30
    readonly property int fieldGap: compact ? 10 : 16
    readonly property var inputs: Theme.model >= 3 ? [0,1,2,3,4,5,6,7,8,9,10,11,14,15,16,17,18,19,20,21,22,23]
                                                 : [0,1,2,3,4,5,6,7,8,9,10,11,16,17,18,19]
    readonly property var names: ["A","B","Select","Start","→","←","↑","↓","R","L","X","Y","","","ZL","ZR",
                                  "◉ →","◉ ←","◉ ↑","◉ ↓","C →","C ←","C ↑","C ↓"]
    readonly property var profiles: [Theme.t("Desktop","デスクトップ"), Theme.t("Game","ゲーム"), Theme.t("Media","メディア")]
    readonly property string assignment: Hub.cfg["key" + selected] ?? "-"
    readonly property int mode: Number(Hub.cfg["mode" + selected] ?? 0)
    onInputsChanged: if (!inputs.includes(selected)) selected = 0

    function controlName(index: int): string {
        if (index >= 4 && index <= 7)
            return Theme.t("D-pad ", "十字ボタン ") + names[index]
        if (index >= 20)
            return Theme.t("C-stick ", "C スティック ") + names[index].slice(-1)
        if (index >= 16)
            return Theme.t("Circle Pad ", "スライドパッド ") + names[index].slice(-1)
        return names[index]
    }

    component Caption: Label {
        Layout.fillWidth: true
        font.weight: Font.DemiBold
        color: Theme.ink
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
    }

    component Note: Label {
        Layout.fillWidth: true
        color: Theme.dim
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        lineHeight: 1.2
        font.pixelSize: Math.round(13 * Theme.scale)
    }

    component PaneTab: TabButton {
        id: tab
        required property string symbol
        readonly property bool withIcon: width > 106 * Theme.scale
        implicitHeight: Math.max(36, tabText.implicitHeight + 14)
        padding: 0
        focusPolicy: Qt.StrongFocus
        hoverEnabled: true
        contentItem: RowLayout {
            spacing: 5
            Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
            Glyph {
                visible: tab.withIcon
                name: tab.symbol
                ink: tab.checked ? Theme.blue : Theme.dim
                Layout.preferredWidth: 16
                Layout.preferredHeight: 16
            }
            Label {
                id: tabText
                text: tab.text
                color: tab.checked ? Theme.blue : Theme.ink
                font.pixelSize: Math.round(13 * Theme.scale)
                font.weight: tab.checked ? Font.DemiBold : Font.Medium
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                Layout.maximumWidth: Math.max(1, tab.width - (tab.withIcon ? 28 : 8))
            }
            Item { Layout.fillWidth: true; Layout.minimumWidth: 0 }
        }
        background: Rectangle {
            radius: 10
            color: tab.checked ? Theme.bg : tab.hovered ? Theme.tint : "transparent"
            border.width: tab.visualFocus ? 2 : 1
            border.color: tab.visualFocus ? Theme.blue : tab.checked ? Theme.rule : "transparent"
            Behavior on color { enabled: Motion.enabled; ColorAnimation { duration: 90 } }
        }
    }

    component Adjustment: ColumnLayout {
        id: adjustment
        required property string label
        required property string field
        required property real low
        required property real high
        required property real step
        Layout.fillWidth: true
        spacing: 1
        RowLayout {
            Layout.fillWidth: true
            Caption { text: adjustment.label }
            Label {
                text: Number(Hub.cfg[adjustment.field] ?? 0).toFixed(adjustment.step < 1 ? 1 : 0)
                color: Theme.blue
                font.weight: Font.DemiBold
            }
        }
        Slider {
            id: slider
            Layout.fillWidth: true
            implicitHeight: 32
            Accessible.name: adjustment.label
            from: adjustment.low
            to: adjustment.high
            stepSize: adjustment.step
            value: Number(Hub.cfg[adjustment.field] ?? 0)
            onMoved: Hub.set(adjustment.field, value)
            background: Rectangle {
                x: slider.leftPadding
                y: slider.topPadding + (slider.availableHeight - height) / 2
                width: slider.availableWidth
                height: 5
                radius: 3
                color: Theme.rule
                Rectangle {
                    width: parent.width * slider.visualPosition
                    height: parent.height
                    radius: 3
                    color: Theme.main
                }
            }
            handle: Rectangle {
                implicitWidth: 18
                implicitHeight: 18
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: slider.topPadding + (slider.availableHeight - height) / 2
                color: slider.pressed ? Theme.tint : Theme.bg
                radius: 9
                border.width: slider.visualFocus ? 4 : 3
                border.color: slider.visualFocus ? Theme.blue : Theme.main
            }
        }
    }

    ColumnLayout {
        id: content
        anchors.centerIn: parent
        width: Math.min(1160, Math.max(0, controller.width - controller.margin * 2))
        height: Math.min(Math.max(0, controller.height - controller.margin * 2),
                         Math.max(500, width * 0.64, 446 * Theme.scale))
        spacing: controller.gap

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            spacing: controller.tight ? 10 : 14
            Label {
                text: Theme.t("Controller","コントローラー")
                color: Theme.ink
                font.pixelSize: Math.round((controller.compact ? 23 : 27) * Theme.scale)
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
                Layout.minimumWidth: 0
            }
            Label {
                visible: !controller.tight
                text: Theme.t("Profile","プロファイル")
                color: Theme.dim
            }
            DropSelect {
                objectName: "controllerProfile"
                dark: Theme.dark
                Layout.preferredWidth: Math.round(157 * Math.min(1.3, Theme.scale))
                model: controller.profiles
                currentIndex: Hub.cfg.profile
                Accessible.name: Theme.t("Profile","プロファイル")
                onActivated: index => Hub.set("profile", index)
            }
            Rectangle {
                Layout.preferredWidth: 1
                Layout.preferredHeight: 23
                Layout.leftMargin: controller.tight ? 1 : 6
                Layout.rightMargin: controller.tight ? 1 : 6
                color: Theme.rule
            }
            Option {
                Layout.fillWidth: false
                label: Theme.t("Allow PC control", "PC 操作を許可")
                key: "input"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            spacing: controller.gap

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                radius: 17
                color: Theme.side
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: controller.compact ? 10 : 16
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: false
                        spacing: 2
                        Label {
                            Layout.leftMargin: 6
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: Theme.models[Theme.model]
                            font.weight: Font.DemiBold
                            color: Theme.ink
                            elide: Text.ElideRight
                        }
                        CmdButton {
                            objectName: "controllerResetView"
                            symbol: "rotate-ccw"
                            quiet: true
                            horizontalPadding: 9
                            Accessible.name: Theme.t("Reset view", "正面に戻す")
                            ToolTip.visible: hovered || visualFocus
                            ToolTip.text: Accessible.name
                            onClicked: {
                                modelView.home()
                                modelView.yaw = 0
                                modelView.pitch = 0
                            }
                        }
                        CmdButton {
                            objectName: "controllerAppearance"
                            symbol: "palette"
                            text: controller.tight ? "" : Theme.t("Model & color", "機種とカラー")
                            quiet: true
                            horizontalPadding: 9
                            Accessible.name: Theme.t("Model & color", "機種とカラー")
                            ToolTip.visible: controller.tight && (hovered || visualFocus)
                            ToolTip.text: Accessible.name
                            onClicked: controller.configureDevice()
                        }
                    }
                    DeviceView {
                        id: modelView
                        objectName: "controllerModel"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 0
                        monitor: null
                        deviceModel: Theme.model
                        shellColor: Theme.shell
                        innerColor: Theme.inside
                        lidAngle: 180
                        mapping: true
                        assignment: controller.names[controller.selected] + "\n" + controller.assignment
                        interactive: false
                        japanese: Theme.ja
                        dark: Theme.dark
                        demo: false
                        held: Hub.live.buttons ?? 0
                        selected: controller.selected
                        pitch: 8
                        yaw: 0
                        Accessible.role: Accessible.Graphic
                        Accessible.name: Theme.models[Theme.model] + " · " + controller.controlName(controller.selected)
                                         + " → " + controller.assignment
                        onPicked: button => {
                            controller.selected = button
                            tabs.currentIndex = 0
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        Layout.bottomMargin: 6
                        text: Theme.t("Select a button or drag to rotate.", "ボタンを選択 · ドラッグで回転")
                        font.pixelSize: Math.round(13 * Theme.scale)
                        horizontalAlignment: Text.AlignHCenter
                        color: Theme.dim
                        wrapMode: Text.Wrap
                    }
                }
            }

            ColumnLayout {
                id: inspector
                Layout.preferredWidth: Math.max(284, Math.min(434, (content.width - controller.gap) * 0.44))
                Layout.fillWidth: false
                Layout.fillHeight: true
                Layout.minimumHeight: 0
                spacing: controller.fieldGap
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: tabs.implicitHeight + 8
                    radius: 14
                    color: Theme.side
                    TabBar {
                        id: tabs
                        objectName: "controllerTabs"
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 1
                        padding: 0
                        background: Item {}
                        onCurrentIndexChanged: {
                            if (editor && editor.contentItem)
                                editor.contentItem.contentY = 0
                        }
                        PaneTab {
                            text: Theme.t("Buttons", "ボタン")
                            symbol: "gamepad-2"
                        }
                        PaneTab {
                            text: controller.tight ? Theme.t("Pointer", "マウス") : Theme.t("Pointer", "ポインター")
                            symbol: "mouse-pointer-2"
                            Accessible.name: Theme.t("Pointer and gyro", "ポインターとジャイロ")
                        }
                        PaneTab {
                            text: Theme.t("Apps", "アプリ")
                            symbol: "panels-top-left"
                        }
                    }
                }
                ScrollView {
                    id: editor
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    contentWidth: availableWidth
                    contentHeight: fields.implicitHeight
                    clip: true
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ColumnLayout {
                        id: fields
                        width: Math.max(0, editor.availableWidth - (editor.contentHeight > editor.availableHeight ? 15 : 1))
                        spacing: controller.fieldGap

                        ColumnLayout {
                            visible: tabs.currentIndex === 0
                            Layout.fillWidth: true
                            spacing: controller.fieldGap
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Caption { text: Theme.t("3DS control", "3DS のボタン") }
                                DropSelect {
                                    objectName: "controllerButton"
                                    dark: Theme.dark
                                    Layout.fillWidth: true
                                    Accessible.name: Theme.t("3DS control", "3DS のボタン")
                                    model: controller.inputs.map(n => controller.controlName(n))
                                    currentIndex: controller.inputs.indexOf(controller.selected)
                                    onActivated: index => controller.selected = controller.inputs[index]
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Caption { text: Theme.t("PC input", "PC の割り当て") }
                                DropSelect {
                                    objectName: "controllerAssignment"
                                    dark: Theme.dark
                                    Layout.fillWidth: true
                                    Accessible.name: controller.controlName(controller.selected) + Theme.t(" assignment", " の割り当て")
                                    model: Hub.info.keys
                                    currentIndex: Hub.info.keys.indexOf(controller.assignment)
                                    onActivated: index => Hub.set("key" + controller.selected, Hub.info.keys[index])
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Caption { text: Theme.t("Trigger", "動作") }
                                DropSelect {
                                    objectName: "controllerTrigger"
                                    dark: Theme.dark
                                    Layout.fillWidth: true
                                    Accessible.name: Theme.t("Trigger", "動作")
                                    model: [Theme.t("Hold", "通常"), Theme.t("Long press", "長押し"), Theme.t("Toggle", "切り替え")]
                                    currentIndex: controller.mode
                                    onActivated: index => Hub.set("mode" + controller.selected, index)
                                }
                            }
                            Note {
                                text: controller.mode === 1 ? Theme.t("Hold for 450 ms to activate.", "450 ミリ秒以上押すと動作します。")
                                    : controller.mode === 2 ? Theme.t("Press once to start, again to release.", "押すたびに入力と解除が切り替わります。")
                                    : Theme.t("The input stays active while you hold the button.", "ボタンを押している間だけ入力します。")
                            }
                        }

                        ColumnLayout {
                            visible: tabs.currentIndex === 1
                            Layout.fillWidth: true
                            spacing: controller.fieldGap
                            Adjustment {
                                label: Theme.t("Sensitivity", "感度")
                                field: "speed"
                                low: 0.1
                                high: 4
                                step: 0.1
                            }
                            Adjustment {
                                label: Theme.t("Dead zone", "デッドゾーン")
                                field: "dead"
                                low: 0
                                high: 100
                                step: 1
                            }
                            Option { key: "invert"; label: Theme.t("Invert Y", "上下を反転") }
                            Option { key: "gyro"; label: Theme.t("Gyro mouse", "ジャイロマウス") }
                            CmdButton {
                                symbol: "rotate-ccw"
                                text: Theme.t("Recenter gyro", "中心をリセット")
                                onClicked: Hub.run("center")
                            }
                        }

                        ColumnLayout {
                            visible: tabs.currentIndex === 2
                            Layout.fillWidth: true
                            spacing: controller.fieldGap
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Caption { text: Theme.t("Limit control to", "操作先を限定") }
                                RoundedField {
                                    objectName: "controllerFocus"
                                    dark: Theme.dark
                                    Layout.fillWidth: true
                                    text: Hub.cfg.focus
                                    placeholderText: Theme.t("Any app", "空欄ですべてのアプリ")
                                    Accessible.name: Theme.t("Only control this executable", "操作する実行ファイル名")
                                    maximumLength: 512
                                    onEditingFinished: Hub.set("focus", text.trim())
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Caption {
                                    text: Theme.t("Switch to this profile for", "このプロファイルを使うアプリ")
                                }
                                RoundedField {
                                    objectName: "controllerApp"
                                    dark: Theme.dark
                                    Layout.fillWidth: true
                                    text: Hub.cfg["app" + Hub.cfg.profile]
                                    placeholderText: Theme.t("Executable name", "実行ファイル名")
                                    Accessible.name: controller.profiles[Hub.cfg.profile] + Theme.t(" profile executable", " の実行ファイル名")
                                    maximumLength: 512
                                    onEditingFinished: Hub.set("app" + Hub.cfg.profile, text.trim())
                                }
                            }
                            Option { key: "virtual"; label: Theme.t("Virtual gamepad", "仮想パッド") }
                            Note {
                                visible: Hub.cfg.virtual
                                color: Hub.live.pad ? Theme.green : Theme.dim
                                text: Hub.live.pad ? Theme.t("Sending gamepad input", "仮想パッド出力中")
                                    : Theme.t("No output. Windows requires ViGEmBus and the system ViGEmClient. Linux requires uinput access.",
                                              "出力なし。Windows は導入済みの ViGEmBus とシステムの ViGEmClient、Linux は uinput 権限が必要です。")
                            }
                        }
                    }
                }
            }
        }
    }
}

