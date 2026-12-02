pragma Singleton
import QtQuick

QtObject {
    property var colors: ({})
    readonly property bool active: colors.background !== undefined

    function color(role: string, fallback: color): color {
        const chosen = colors[role]
        return chosen === undefined ? fallback : Qt.rgba(chosen.r, chosen.g, chosen.b, fallback.a)
    }

    function inkOn(surface: color): color {
        const linear = channel => channel <= 0.04045
            ? channel / 12.92 : Math.pow((channel + 0.055) / 1.055, 2.4)
        const lightness = 0.2126 * linear(surface.r) + 0.7152 * linear(surface.g) + 0.0722 * linear(surface.b)
        return lightness > 0.179 ? "#000000" : "#ffffff"
    }
}
