pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: Hub.cfg.theme === 2 || (Hub.cfg.theme === 0 && Hub.info.dark)
    readonly property bool ja: Hub.cfg.language === 2 || (Hub.cfg.language === 0 && Hub.info.systemJa)
    readonly property real scale: Hub.cfg.scale / 100
    readonly property color bg: dark ? "#14161b" : "#ffffff"
    readonly property color side: dark ? "#1c1f26" : "#f4f6f9"
    readonly property color ink: dark ? "#f3f5fa" : "#162132"
    readonly property color dim: dark ? "#a6afc2" : "#5e697a"
    readonly property color rule: dark ? "#303642" : "#e1e6ed"
    readonly property color tint: dark ? "#233960" : "#e4ecff"
    readonly property color blue: dark ? "#90b7ff" : "#245bdb"
    readonly property color main: "#295fdf"
    readonly property color green: dark ? "#62deb2" : "#118358"
    readonly property color alert: dark ? "#ff978f" : "#af392f"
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
    function t(en: string, jp: string): string { return ja ? jp : en }
}
