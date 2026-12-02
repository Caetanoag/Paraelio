pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    required property PlaylistController playlists
    required property color accent
    property string videoId: ""
    property string trackTitle: ""

    title: qsTr("Adicionar à playlist")
    modal: true
    focus: true
    padding: 20
    closePolicy: Popup.CloseOnEscape

    palette {
        window: Theme.color("surface", "#151622")
        windowText: Theme.color("foreground", "#f3f5fc")
        base: Theme.color("input", "#202232")
        text: Theme.color("foreground", "#f3f5fc")
        button: Theme.color("surface", "#252739")
        buttonText: Theme.color("foreground", "#f3f5fc")
    }

    background: Rectangle {
        radius: 18
        color: Theme.color("surface", "#151622")
        border.color: Theme.color("border", "#3a435a")
    }

    function openTrack(id: string, name: string): void {
        if (id.length === 0 || !playlists.canEdit)
            return
        videoId = id
        trackTitle = name
        open()
        playlists.loadDestinations()
    }

    onClosed: playlists.clearDestinations()

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: dialog.trackTitle || qsTr("Faixa sem título")
            color: Theme.color("foreground", "#d5def5")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.playlists.working ? qsTr("Carregando suas playlists…")
                : dialog.playlists.canEdit ? dialog.playlists.message
                : qsTr("Aguardando conexão com a conta.")
            color: Theme.color("muted", "#bfc8dc")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }

        ComboBox {
            id: destination
            Layout.fillWidth: true
            model: dialog.playlists.destinations
            textRole: "title"
            valueRole: "id"
            visible: count > 0
            enabled: dialog.playlists.canEdit
            Accessible.name: qsTr("Playlist de destino")

            contentItem: Text {
                leftPadding: 8
                rightPadding: destination.indicator.width + 8
                text: destination.displayText
                textFormat: Text.PlainText
                color: dialog.palette.text
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }

            delegate: ItemDelegate {
                id: option
                required property string title
                width: destination.width
                text: title
                contentItem: Text {
                    text: option.text
                    textFormat: Text.PlainText
                    color: dialog.palette.text
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            ActionButton {
                text: qsTr("Atualizar lista")
                showLabel: true
                visible: destination.count === 0 && dialog.playlists.canEdit
                onClicked: dialog.playlists.loadDestinations()
            }

            Item { Layout.fillWidth: true }

            ActionButton {
                text: qsTr("Cancelar")
                showLabel: true
                onClicked: dialog.close()
            }

            ActionButton {
                text: qsTr("Adicionar")
                showLabel: true
                emphasized: true
                accent: dialog.accent
                enabled: dialog.playlists.canEdit && destination.currentIndex >= 0
                onClicked: {
                    if (dialog.playlists.addTrack(destination.currentValue, dialog.videoId))
                        dialog.close()
                }
            }
        }
    }
}
