pragma Singleton
import QtQuick
import Dualink.Viewer

QtObject {
    readonly property bool dark: Hub.cfg.theme === 2 || (Hub.cfg.theme === 0 && Hub.info.dark)
    readonly property int language: Hub.cfg.language || Hub.info.systemLanguage
    readonly property bool ja: language === 2
    readonly property real scale: Hub.cfg.scale / 100
    readonly property color bg: dark ? "#122338" : "#f3f8fb"
    readonly property color side: dark ? "#20374f" : "#e2edf4"
    readonly property color paper: dark ? "#182d44" : "#ffffff"
    readonly property color ink: dark ? "#f2faff" : "#1a3950"
    readonly property color dim: dark ? "#b4cbdd" : "#456074"
    readonly property color rule: dark ? "#385771" : "#c0d3df"
    readonly property color tint: dark ? "#1f4e65" : "#ccf4fb"
    readonly property color blue: dark ? "#82e2ff" : "#006b9c"
    readonly property color main: "#0075b9"
    readonly property color green: dark ? "#68f2bf" : "#007354"
    readonly property color cursor: dark ? "#54ffce" : "#00c391"
    readonly property color alert: dark ? "#ffaaa2" : "#ad2d36"
    readonly property color chromeTop: dark ? "#314b67" : "#ffffff"
    readonly property color chromeBase: dark ? "#16283d" : "#d8e3ec"
    readonly property int titleSize: Math.round(25 * scale)
    readonly property int bodySize: Math.round(15 * scale)
    readonly property int captionSize: Math.round(13 * scale)
    readonly property var pageNames: [t("Home","ホーム"), t("3DS Mirroring","3DSミラーリング"),
        t("PC remote","PC リモート"), t("Controller","コントローラー"),
        t("Action panel","操作パネル"), t("Files","ファイル"), t("Settings","設定")]
    readonly property var pageIcons: ["home","viewer","remote","pad","panel","files","settings"]
    readonly property var models: ja ? ["ニンテンドー3DS","3DS LL","ニンテンドー2DS","New 3DS","New 3DS LL","New 2DS LL"]
                                     : ["Nintendo 3DS","3DS XL","Nintendo 2DS","New 3DS","New 3DS XL","New 2DS XL"]
    readonly property int detected: {
        const ip = Hub.live.active ? Hub.live.peer : Hub.cfg.ip
        const n = Number(ip ? Hub.cfg.knownDevices[ip] ?? -1 : Hub.cfg.lastDevice)
        if (n < 0 || n > 5 || !Number.isInteger(n)) return -1
        if (!Hub.live.active && ((Hub.cfg.model === 1 && n < 3) || (Hub.cfg.model === 2 && n >= 3))) return -1
        return n
    }
    readonly property int model: Hub.cfg.deviceMode > 0 ? Hub.cfg.deviceMode - 1
                                                       : detected >= 0 ? detected : Hub.cfg.model === 2 ? 0 : 4
    readonly property color shell: Hub.cfg["shell" + model]
    readonly property color inside: Hub.cfg["inside" + model]
    readonly property bool liveLid: !!Hub.cfg.lidSync && !!Hub.live.active && model !== 2
                                     && detected === model && (Hub.live.lid === 0 || Hub.live.lid === 1)
    readonly property real angle: model === 2 ? 180 : liveLid && Hub.live.lid === 1 ? 0 : Hub.cfg.openAngle
    function t(en: string, jp: string): string { return I18n.text(language, en, jp) }
}
