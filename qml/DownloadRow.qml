pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: row

    required property var entry
    required property bool editable
    required property color accent
    signal playRequested()
    signal removeRequested()
    signal cancelRequested()
    signal retryRequested()

    readonly property bool complete: entry.state === "complete"
    readonly property bool active: entry.state === "queued" || entry.state === "downloading"

    function sizeText(bytes: real): string {
        return (bytes / (1024 * 1024)).toFixed(1) + " MiB"
    }

    RowLayout {
        Layout.fillWidth: true

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 0

            Label {
                Layout.fillWidth: true
                text: row.entry.title || ""
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("%1 · %2").arg(row.entry.artist || "").arg(row.entry.license || "")
                textFormat: Text.PlainText
                opacity: 0.85
                elide: Text.ElideRight
            }
        }

        ActionButton {
            visible: row.complete
            enabled: row.editable
            symbol: "play"
            text: qsTr("Reproduzir")
            accent: row.accent
            diameter: 31
            onClicked: row.playRequested()
        }

        ActionButton {
            visible: row.complete
            enabled: typeof row.entry.source_url === "string"
                && row.entry.source_url.startsWith("https://commons.wikimedia.org/wiki/File:")
            text: qsTr("Origem")
            showLabel: true
            accent: row.accent
            diameter: 31
            onClicked: Qt.openUrlExternally(row.entry.source_url)
        }

        ActionButton {
            visible: row.active
            enabled: row.editable
            text: qsTr("Cancelar")
            showLabel: true
            diameter: 31
            onClicked: row.cancelRequested()
        }

        ActionButton {
            visible: !row.active && !row.complete
            enabled: row.editable
            text: qsTr("Tentar novamente")
            showLabel: true
            diameter: 31
            onClicked: row.retryRequested()
        }

        ActionButton {
            visible: !row.active
            enabled: row.editable
            symbol: "close"
            text: qsTr("Remover")
            accent: row.accent
            diameter: 31
            onClicked: row.removeRequested()
        }
    }

    ProgressBar {
        Layout.fillWidth: true
        visible: row.active
        from: 0
        to: Math.max(1, row.entry.total || 0)
        value: row.entry.received || 0
        indeterminate: row.entry.state === "downloading" && !(row.entry.total > 0)
    }

    Label {
        Layout.fillWidth: true
        visible: !row.complete
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        text: {
            if (row.entry.error)
                return row.entry.error
            if (row.entry.state === "queued")
                return qsTr("Na fila")
            if (row.entry.state === "cancelled")
                return qsTr("Cancelado")
            if (row.entry.total > 0)
                return qsTr("%1 de %2").arg(row.sizeText(row.entry.received || 0))
                                        .arg(row.sizeText(row.entry.total))
            return qsTr("%1 baixados").arg(row.sizeText(row.entry.received || 0))
        }
    }
}
