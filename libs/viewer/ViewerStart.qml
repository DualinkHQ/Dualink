pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ScrollView {
    id: start
    required property GameMonitor monitor
    required property int language
    required property bool dark
    required property string address
    required property string stateText
    required property bool running
    required property bool networkError
    required property Component preview
    readonly property color ink: dark ? "#f3f5fa" : "#162132"
    readonly property color dim: dark ? "#abb8ca" : "#59667a"
    readonly property bool compact: availableHeight < 435
    readonly property int noteSize: Math.round(Math.max(13, start.font.pixelSize*.88))
    readonly property bool wide: availableWidth >= 730
    readonly property bool waiting: monitor.link === 1 || monitor.link === 2
    readonly property bool retry: (monitor.link > 3 || networkError) && !waiting
    readonly property string target: addressField.value
    signal requested()
    signal cancel()
    signal network()
    function validate(): bool { return addressField.validate() }
    function reset(): void { addressField.reset() }
    function t(en: string, ja: string): string { return I18n.text(start.language,en,ja) }

    clip: true
    implicitHeight: 0
    implicitWidth: 0
    contentWidth: availableWidth
    contentHeight: Math.max(availableHeight, actions.implicitHeight + (compact ? 10 : 24))
    ScrollBar.vertical.policy: contentHeight > availableHeight ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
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
            gradient: Gradient {
                GradientStop { position: 0; color: "#00a5d7" }
                GradientStop { position: 1; color: "#0063b2" }
            }
            border.color: start.dark ? "#78e0ff" : "#0378a8"
            Label {
                anchors.centerIn: parent
                text: step.number
                color: "white"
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
                font.pixelSize: Math.max(16,start.font.pixelSize)
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                visible: step.detail.length > 0
                text: step.detail
                color: start.dim
                wrapMode: Text.Wrap
                font.pixelSize: start.noteSize
                lineHeight: 1.15
            }
        }
    }

    Item {
        width: start.availableWidth
        height: start.contentHeight
        RowLayout {
            anchors.centerIn: parent
            height: parent.height
            width: Math.min(start.wide ? 980 : 470, parent.width - 24)
            spacing: Math.round(Math.min(50, width * 0.045))
            Loader {
                active: start.visible && start.wide
                visible: active
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                readonly property real previewHeight: Math.max(0,Math.min(start.availableHeight - 18, 490, width * 1.08))
                Layout.preferredHeight: previewHeight
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: (start.availableHeight - previewHeight) / 2
                sourceComponent: start.preview
            }
            ColumnLayout {
                id: actions
                Layout.preferredWidth: start.wide ? Math.min(484, parent.width * .57) : parent.width
                Layout.fillWidth: !start.wide
                spacing: start.compact ? 10 : 17
                Step {
                    number: 1
                    title: start.t("Choose “Play on PC” in Dualink on your 3DS", "3DS の Dualink で「ゲームを映す」を選ぶ")
                    detail: start.t("Dualink loads the bundled NTR-HR 3.6 HR and returns to HOME. Luma3DS v13+ with the 3GX loader is required.",
                                    "NTR-HR 3.6 HR を読み込んで HOME に戻ります。Luma3DS v13 以降の 3GX ローダーが必要です。")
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
                            text: start.t("Network", "接続設定")
                            symbol: "sliders-horizontal"
                            onClicked: start.network()
                        }
                    }
                    ConsoleAddress {
                        id: addressField
                        fieldName: "viewerAddress"
                        Layout.fillWidth: true
                        address: start.address
                        monitor: start.monitor
                        language: start.language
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
                        symbol: "play"
                        dark: start.dark
                        enabled: !start.waiting
                        text: start.waiting ? start.t("Connecting…", "接続中…")
                            : start.networkError ? start.t("Choose a network", "PC の LAN を選択")
                            : start.retry ? start.t("Try again", "再試行") : start.t("Start mirroring", "ミラーリングを開始")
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
                    font.pixelSize: start.noteSize
                    lineHeight: 1.15
                    color: start.dim
                    text: start.t("Use the same trusted network. Video and controls are unencrypted.",
                                  "映像と操作は暗号化されません。信頼できる LAN を使ってください。")
                }
            }
        }
    }
}
