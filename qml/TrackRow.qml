import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ItemDelegate {
    id: row

    required property var entry
    property color accent: "#8495bd"
    property bool currentTrack: false
    property bool pastTrack: false
    property bool available: true
    property bool canQueue: false
    property bool canStartRadio: false
    property string detail: entry.subtitle || ""
    property string actionLabel
    property bool showActions: false
    property bool showPlaylistActions: false
    property bool playlistActionsEnabled: false
    signal secondaryAction()
    signal radioRequested()
    signal playlistActionsRequested()

    implicitHeight: 62
    leftPadding: 10
    rightPadding: 9
    topPadding: 8
    bottomPadding: 8
    hoverEnabled: true
    font.family: "Noto Sans"
    opacity: pastTrack && !hovered && !highlighted ? 0.62 : 1
    Accessible.name: [entry.title || qsTr("Sem título"), detail].filter(Boolean).join(", ")

    function timeText(value: var): string {
        if (typeof value === "string")
            return value
        if (typeof value !== "number" || value <= 0)
            return ""
        const seconds = Math.floor(value)
        return Math.floor(seconds / 60) + ":" + String(seconds % 60).padStart(2, "0")
    }

    background: Rectangle {
        radius: 11
        color: row.currentTrack ? Qt.rgba(row.accent.r, row.accent.g, row.accent.b, 0.24)
            : row.hovered || row.highlighted ? "#1effffff" : "#0cffffff"
        border.width: row.visualFocus || row.highlighted ? 1 : 0
        border.color: row.accent

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 3
            height: 25
            radius: 1.5
            color: row.accent
            visible: row.currentTrack
        }
    }

    contentItem: RowLayout {
        spacing: 11

        Rectangle {
            Layout.preferredWidth: 42
            Layout.preferredHeight: 42
            radius: 6
            color: Theme.color("surface", "#282a3e")
            clip: true

            Glyph {
                anchors.centerIn: parent
                name: row.entry.kind === "artist" ? "now" : row.entry.kind === "playlist" ? "queue" : "note"
                color: Theme.color("muted", "#b4c0db")
            }

            Image {
                anchors.fill: parent
                source: row.entry.thumbnail || ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                sourceSize.width: 84
                sourceSize.height: 84
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: row.entry.title || qsTr("Sem título")
                color: row.currentTrack ? Theme.color("foreground", Qt.lighter(row.accent, 1.55)) : Theme.color("foreground", "#f4f4fb")
                font.family: row.font.family
                font.pixelSize: 15
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }

            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: row.detail
                color: Theme.color("muted", "#b5bdd3")
                font.family: row.font.family
                font.pixelSize: 13
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }
        }

        Text {
            visible: text.length > 0
            text: row.timeText(row.entry.duration)
            color: Theme.color("muted", "#bcc3d6")
            font.family: row.font.family
            font.pixelSize: 13
            textFormat: Text.PlainText
        }

        ActionButton {
            visible: row.canStartRadio
            enabled: row.available
            text: qsTr("Iniciar rádio")
            symbol: "radio"
            diameter: 32
            onClicked: row.radioRequested()
        }

        ActionButton {
            visible: row.canQueue || row.showActions
            enabled: row.available
            text: row.actionLabel
            symbol: row.showActions ? "more" : "add"
            diameter: 32
            onClicked: row.secondaryAction()
        }

        ActionButton {
            visible: row.showPlaylistActions
            enabled: row.playlistActionsEnabled
            text: qsTr("Opções de playlist")
            symbol: "more"
            diameter: 32
            onClicked: row.playlistActionsRequested()
        }
    }
}
