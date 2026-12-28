pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Dualink.Viewer

Popup {
    popupType: Popup.Item
    Overlay.modal: Rectangle { radius: Qt.platform.os === "windows" && Window.visibility === Window.Windowed ? 16 : 0; color: "#7608101c" }
    enter: Reveal {}
    exit: Dismiss {}
    id: root
    function previewColor(): void { if (Hub.info.review) picker.choose(selectedColor) }
    property bool inside: false
    readonly property string colorKey: (inside ? "inside" : "shell") + Theme.model
    readonly property color selectedColor: inside ? Theme.inside : Theme.shell
    readonly property var finishes: ["#272a30","#e8e9e8","#88919f","#285385","#103346","#72c9d0",
        "#d1404b","#892537","#df829a","#5b4e99","#94bd47","#eda838"]
    modal: true
    focus: true
    padding: 23
    width: Math.min(parent.width-32,890)
    height: Math.min(parent.height-24,578)
    background: Sheet { dark: Theme.dark }
    ColumnLayout {
        anchors.fill: parent
        spacing: 16
        RowLayout {
            PageTitle { text: Theme.t("Device appearance","本体の表示設定"); icon: "connect"; small: true }
            CmdButton { text: Theme.t("Done","完了"); primary: true; onClicked: root.close() }
        }
        RowLayout {
            spacing: 20
            Layout.fillHeight: true
            Rectangle {
                Layout.fillHeight: true
                Layout.fillWidth: true
                radius: 11
                color: Theme.side
                DeviceView {
                    id: preview
                    anchors.fill: parent
                    anchors.margins: 14
                    anchors.bottomMargin: 40
                    monitor: null
                    deviceModel: Theme.model
                    shellColor: Theme.shell
                    innerColor: Theme.inside
                    lidAngle: Theme.angle
                    interactive: false
                    dark: Theme.dark
                    demo: false
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom; anchors.bottomMargin: 14
                    text: Theme.t("Drag to rotate · Double-click to reset","ドラッグで回転・ダブルクリックでリセット")
                    color: Theme.dim; font.pixelSize: 12
                }
            }
            ScrollView {
                id: settings
                Layout.fillHeight: true
                Layout.preferredWidth: 332
                contentWidth: availableWidth
                clip: true
                ColumnLayout {
                    width: settings.availableWidth - 12
                    spacing: 12
                    Label { text: Theme.t("Model","機種"); font.bold: true }
                    DropSelect { dark: Theme.dark;
                        Layout.fillWidth: true
                        model: [Theme.t("Automatic","自動選択")].concat(Theme.models)
                        currentIndex: Hub.cfg.deviceMode
                        onActivated: n => Hub.set("deviceMode",n)
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: Hub.cfg.deviceMode > 0 ? Theme.t("Manual model for the viewer and controls.","ビューアと操作設定に選択した機種を表示します。")
                            : Theme.detected >= 0 ? Theme.t("Paired model · ","登録機種 · ")+Theme.models[Theme.model]
                            : Theme.t("Preview · ","プレビュー · ")+Theme.models[Theme.model]+Theme.t(". Pair the handheld or choose a model for NTR.","。本体をペアリングするか、NTR用の機種を選びます。")
                        color: Theme.dim; font.pixelSize: 12
                    }
                    RowLayout {
                        CmdButton {
                            text: Theme.t("Outer shell","外装"); primary: !root.inside; Layout.fillWidth: true
                            onClicked: root.inside=false
                        }
                        CmdButton {
                            text: Theme.t("Interior","内装"); primary: root.inside; Layout.fillWidth: true
                            onClicked: root.inside=true
                        }
                    }
                    GridLayout {
                        Layout.fillWidth: true; columns: 6; rowSpacing: 6
                        Repeater {
                            model: root.finishes
                            delegate: Button {
                                id: paintChip
                                required property string modelData
                                implicitWidth: 37; implicitHeight: 37
                                Accessible.name: modelData
                                background: Rectangle {
                                    radius: 19
                                    color: "transparent"
                                    border.width: 2
                                    border.color: paintChip.activeFocus || root.selectedColor.toString() === paintChip.modelData ? Theme.blue : "transparent"
                                    Rectangle {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        radius: 16
                                        color: paintChip.modelData
                                        border.width: 1; border.color: "#22102030"
                                    }
                                }
                                onClicked: Hub.set(root.colorKey,modelData)
                            }
                        }
                    }
                    RowLayout {
                        RoundedField { dark: Theme.dark;
                            Layout.fillWidth: true
                            text: root.selectedColor.toString().toUpperCase()
                            validator: RegularExpressionValidator { regularExpression: /#[0-9a-fA-F]{6}/ }
                            Accessible.name: Theme.t("Hex color","カラーコード")
                            onEditingFinished: if (acceptableInput) Hub.set(root.colorKey,text)
                        }
                        CmdButton { text: Theme.t("Custom…","色を選ぶ…"); symbol: "palette"; onClicked: picker.choose(root.selectedColor) }
                    }
                    RowLayout {
                        visible: Theme.model !== 2
                        Label { text: Theme.t("Lid angle","開き角度"); font.bold: true; Layout.fillWidth: true }
                        Label { text: Math.round(Theme.angle)+"°"; color: Theme.blue }
                    }
                    LevelSlider {
                        dark: Theme.dark
                        Layout.fillWidth: true
                        visible: Theme.model !== 2
                        enabled: !(Theme.liveLid && Hub.live.lid === 1)
                        Accessible.name: Theme.t("Lid angle","開き角度")
                        from: 0; to: 180; stepSize: 1; value: Hub.cfg.openAngle
                        onMoved: Hub.set("openAngle",value)
                    }
                    Option {
                        visible: Theme.model !== 2
                        key: "lidSync"
                        label: Theme.t("Follow open / closed state","実機の開閉に追従")
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: Theme.model === 2 ? Theme.t("The original 2DS has a fixed body.","初代 2DS は一体型のため角度は固定です。")
                            : Theme.t("Dualink reports open or closed only. The open angle is manual. Sleep may interrupt Wi-Fi. NTR sends no hinge data.",
                            "実機の Dualink から開閉の2状態を受信します。開いた角度は手動です。スリープ中は通信が途切れる場合があり、NTR では取得できません。")
                        color: Theme.dim; font.pixelSize: 12; lineHeight: 1.25
                    }
                    CmdButton { text: Theme.t("Reset view","向きを戻す"); onClicked: { preview.home(); Hub.set("openAngle",155) } }
                }
            }
        }
    }
    FinishPicker {
        id: picker
        objectName: "colorPicker"
        dark: Theme.dark
        language: Theme.language
        motion: Motion.enabled
        onPicked: value => Hub.set(root.colorKey,value.toString())
    }
}
