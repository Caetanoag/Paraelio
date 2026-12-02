import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: button

    property string symbol
    property color accent: "#8495bd"
    property bool showLabel: false
    property bool selected: false
    property bool emphasized: false
    property int diameter: 36
    property int glyphSize: Math.round(diameter * 0.45)
    readonly property color ink: !emphasized ? Theme.color("foreground", "#f7f7fe")
        : Theme.active ? Theme.inkOn(accent)
        : (accent.r * 0.299 + accent.g * 0.587 + accent.b * 0.114 > 0.56) ? "#10121b" : "#f7f7fe"

    implicitHeight: diameter
    implicitWidth: showLabel ? Math.max(diameter, implicitContentWidth + 24) : diameter
    padding: 0
    hoverEnabled: true
    opacity: enabled ? 1 : 0.38
    Accessible.name: text
    ToolTip.visible: hovered && !showLabel && text.length > 0
    ToolTip.text: text
    ToolTip.delay: 520
    Keys.onReturnPressed: if (enabled) clicked()
    Keys.onEnterPressed: if (enabled) clicked()

    background: Rectangle {
        radius: height / 2
        color: button.emphasized
            ? (button.hovered && !Theme.active ? Qt.lighter(button.accent, 1.16) : button.accent)
            : button.selected ? Qt.rgba(button.accent.r, button.accent.g, button.accent.b, 0.28)
            : button.hovered ? Theme.color("foreground", "#25ffffff") : Theme.color("foreground", "#0effffff")
        border.width: button.visualFocus ? 2 : 1
        border.color: button.visualFocus ? Theme.color("foreground", "#e6ffffff")
            : button.selected ? button.accent : Theme.color("foreground", "#22ffffff")
        scale: button.down ? 0.94 : 1
        Behavior on color { ColorAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }
    }

    contentItem: Item {
        implicitWidth: content.implicitWidth
        implicitHeight: content.implicitHeight

        RowLayout {
            id: content
            anchors.centerIn: parent
            spacing: 7

            Glyph {
                name: button.symbol
                visible: name.length > 0
                color: button.ink
                Layout.preferredWidth: button.glyphSize
                Layout.preferredHeight: button.glyphSize
            }

            Text {
                visible: button.showLabel
                text: button.text
                color: button.ink
                font.pixelSize: 14
                font.weight: button.selected ? Font.DemiBold : Font.Medium
                textFormat: Text.PlainText
            }
        }
    }
}
