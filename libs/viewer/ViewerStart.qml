pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ScrollView {
    id: start
    required property GameMonitor monitor
    required property bool japanese
    required property bool dark
    required property string address
    required property string stateText
    required property bool running
    required property bool networkError
    required property Component preview
    readonly property color ink: dark ? "#f3f5fa" : "#162132"
    readonly property color dim: dark ? "#abb8ca" : "#59667a"
    readonly property color blue: dark ? "#9ac2ff" : "#245bdb"
    readonly property bool wide: availableWidth >= 730
    readonly property bool waiting: monitor.link === 1 || monitor.link === 2
    readonly property bool retry: (monitor.link > 3 || networkError) && !waiting
    readonly property string target: addressField.value
    signal requested()
    signal cancel()
    signal network()
    function validate(): bool { return addressField.validate() }
    function reset(): void { addressField.reset() }
    function t(en: string, ja: string): string { return start.japanese ? ja : en }

    clip: true
    contentWidth: availableWidth
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    component Step: RowLayout {
        id: step
        required property int number
        required property string title
        property string detail
        spacing: 12
        Layout.fillWidth: true
        Rectangle {
            Layout.alignment: Qt.AlignTop
            implicitWidth: 27
            implicitHeight: 27
            radius: 14
            color: start.dark ? "#233960" : "#e4ecff"
            Label {
                anchors.centerIn: parent
                text: step.number
                color: start.blue
                font.weight: Font.Bold
                font.pixelSize: 14
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Label {
                Layout.fillWidth: true
                Layout.minimumHeight: 27
                verticalAlignment: Text.AlignVCenter
                text: step.title
                color: start.ink
                font.pixelSize: 16
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                visible: step.detail.length > 0
                text: step.detail
                color: start.dim
                wrapMode: Text.Wrap
                lineHeight: 1.24
            }
        }
    }

    Item {
        width: start.availableWidth
        height: Math.max(start.availableHeight, actions.implicitHeight + 32)
        RowLayout {
            anchors.centerIn: parent
            width: Math.min(start.wide ? 900 : 446, parent.width - 24)
            spacing: Math.max(26, Math.min(55, width * 0.06))
            Loader {
                active: start.visible && start.wide
                visible: active
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.preferredHeight: Math.max(240, Math.min(505, width * 1.08))
                sourceComponent: start.preview
            }
            ColumnLayout {
                id: actions
                Layout.preferredWidth: start.wide ? Math.min(418, parent.width * 0.52) : parent.width
                Layout.fillWidth: !start.wide
                spacing: 18
                Step {
                    number: 1
                    title: start.t("Choose “Play on PC” in Dualink on your 3DS", "3DS の Dualink で「ゲームを映す」を選ぶ")
                    detail: start.t("Dualink loads the bundled NTR-HR 3.6 HR and returns to HOME. Luma3DS v13+ with the 3GX loader is required.",
                                    "Dualinkが同梱のNTR-HR 3.6 HRを読み込んでHOMEに戻ります。Luma3DS v13以降の3GXローダーが必要です。")
                }
                Step {
                    number: 2
                    title: start.t("Open the game from the HOME Menu", "HOME メニューからゲームを起動する")
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: start.dark ? "#313947" : "#e1e6ef" }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: start.t("3DS IP address", "3DS の IP アドレス")
                            font.weight: Font.DemiBold
                            color: start.ink
                        }
                        VButton {
                            objectName: "viewerNetwork"
                            dark: start.dark
                            subtle: !start.networkError
                            text: start.t("PC network", "PC の LAN を変更")
                            onClicked: start.network()
                        }
                    }
                    ConsoleAddress {
                        id: addressField
                        fieldName: "viewerAddress"
                        Layout.fillWidth: true
                        address: start.address
                        monitor: start.monitor
                        japanese: start.japanese
                        dark: start.dark
                        showApply: false
                        onAccepted: start.requested()
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: !addressField.invalid && (start.running || start.retry)
                        text: start.stateText
                        color: start.retry ? (start.dark ? "#ffab92" : "#a43c26") : start.dim
                        wrapMode: Text.Wrap
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 9
                    VButton {
                        objectName: "viewerLaunch"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        primary: true
                        dark: start.dark
                        enabled: !start.waiting
                        text: start.waiting ? start.t("Connecting…", "接続中…")
                            : start.networkError ? start.t("Choose a network", "PC の LAN を選択")
                            : start.retry ? start.t("Try again", "再試行") : start.t("Start viewing", "ゲームを映す")
                        onClicked: start.networkError ? start.network() : addressField.commit()
                    }
                    VButton {
                        objectName: "viewerCancel"
                        visible: start.running
                        Layout.preferredHeight: 42
                        dark: start.dark
                        text: start.t("Cancel", "中止")
                        onClicked: start.cancel()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    lineHeight: 1.24
                    color: start.dim
                    text: start.t("Use the same trusted network. Video and controls are unencrypted.",
                                  "映像と操作は暗号化されません。信頼できる同じ LAN でご利用ください。")
                }
            }
        }
    }
}
