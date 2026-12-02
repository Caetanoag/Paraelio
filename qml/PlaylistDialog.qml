pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    required property PlaylistController playlists
    required property color accent
    property bool creating: false
    property bool confirmingDelete: false
    property var playlist: ({})
    readonly property bool editable: creating || playlist.owned === true

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 20
    title: creating ? qsTr("Criar playlist")
        : confirmingDelete ? qsTr("Excluir playlist") : qsTr("Gerenciar playlist")

    palette {
        window: Theme.color("surface", "#151622")
        windowText: Theme.color("foreground", "#f3f5fc")
        base: Theme.color("input", "#202232")
        text: Theme.color("foreground", "#f3f5fc")
    }

    background: Rectangle {
        radius: 18
        color: Theme.color("surface", "#151622")
        border.color: Theme.color("border", "#3a435a")
    }

    function openCreate(): void {
        creating = true
        confirmingDelete = false
        playlist = {}
        nameField.text = ""
        open()
    }

    function openPlaylist(entry: var): void {
        creating = false
        confirmingDelete = false
        playlist = entry
        nameField.text = entry.title || ""
        open()
    }

    function save(): void {
        if (creating ? playlists.create(nameField.text) : playlists.rename(playlist, nameField.text))
            close()
    }

    onOpened: if (editable) nameField.forceActiveFocus()

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.confirmingDelete
                ? qsTr("Excluir “%1” do YouTube Music? Esta ação não pode ser desfeita.")
                    .arg(dialog.playlist.title || qsTr("Sem título"))
                : dialog.creating ? qsTr("A playlist será criada como privada.")
                : dialog.editable ? "" : qsTr("Somente playlists da sua conta podem ser editadas.")
            color: Theme.color("foreground", "#d5def5")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }

        TextField {
            id: nameField
            Layout.fillWidth: true
            visible: dialog.editable && !dialog.confirmingDelete
            enabled: visible && dialog.playlists.canEdit
            placeholderText: qsTr("Nome da playlist")
            Accessible.name: placeholderText
            selectByMouse: true
            onAccepted: if (saveButton.enabled) dialog.save()
        }

        RowLayout {
            Layout.fillWidth: true

            ActionButton {
                visible: dialog.editable && !dialog.creating && !dialog.confirmingDelete
                enabled: dialog.playlists.canEdit
                showLabel: true
                text: qsTr("Excluir…")
                onClicked: dialog.confirmingDelete = true
            }

            Item { Layout.fillWidth: true }

            ActionButton {
                text: dialog.editable ? qsTr("Cancelar") : qsTr("Fechar")
                showLabel: true
                onClicked: dialog.close()
            }

            ActionButton {
                id: saveButton
                visible: dialog.editable && !dialog.confirmingDelete
                enabled: visible && dialog.playlists.canEdit && nameField.text.trim().length > 0
                    && (dialog.creating || nameField.text.trim() !== dialog.playlist.title)
                text: dialog.creating ? qsTr("Criar") : qsTr("Renomear")
                showLabel: true
                emphasized: true
                accent: dialog.accent
                onClicked: dialog.save()
            }

            ActionButton {
                visible: dialog.confirmingDelete
                enabled: visible && dialog.playlists.canEdit
                text: qsTr("Confirmar exclusão")
                showLabel: true
                emphasized: true
                accent: Theme.color("danger", "#ffc0c7")
                onClicked: if (dialog.playlists.remove(dialog.playlist)) dialog.close()
            }
        }
    }
}
