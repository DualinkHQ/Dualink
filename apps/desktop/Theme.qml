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
    function t(en: string, jp: string): string { return ja ? jp : en }
}
