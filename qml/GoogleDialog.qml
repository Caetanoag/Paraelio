pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    required property GoogleController google
    required property color accent
    readonly property bool connected: google.state === "connected"
    readonly property bool awaiting: google.state === "awaiting_browser" || google.state === "exchanging"
    readonly property bool canConnect: ["disconnected", "denied", "cancelled", "timed_out",
        "expired", "error"].indexOf(google.state) >= 0

    title: qsTr("Playlists do YouTube")
    modal: true
    focus: true
    padding: 18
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

    onOpened: google.setVisible(true)
    onClosed: google.setVisible(false)

    function statusText(): string {
        switch (google.state) {
        case "offline": return qsTr("Aguardando o Paraelio Backend.")
        case "loading": return qsTr("Verificando a conexão Google…")
        case "unsupported": return qsTr("Atualize o Paraelio Backend para conectar o Google.")
        case "unconfigured": return qsTr("Configure um cliente Desktop do Google Cloud no Paraelio Backend.")
        case "awaiting_browser": return qsTr("Conclua o consentimento no navegador.")
        case "exchanging": return qsTr("Finalizando a conexão Google…")
        case "denied": return qsTr("O acesso às playlists foi recusado.")
        case "cancelled": return qsTr("Conexão cancelada.")
        case "expired": return qsTr("A autorização expirou. Conecte novamente.")
        case "timed_out": return qsTr("O consentimento expirou. Tente novamente.")
        case "error": return qsTr("Não foi possível concluir a conexão Google.")
        case "connected": return qsTr("Conectado ao Google · somente leitura")
        default: return qsTr("Conecte o Google para consultar suas playlists do YouTube.")
        }
    }

    contentItem: ColumnLayout {
        spacing: 11

        Label {
            Layout.fillWidth: true
            text: dialog.statusText()
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Esta conexão consulta playlists pela API oficial do YouTube. A sessão de reprodução fica no YouTube Music.")
            visible: !dialog.connected && !dialog.awaiting
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            opacity: 0.8
        }

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.google.error
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true

            ActionButton {
                visible: dialog.canConnect
                enabled: !dialog.google.busy
                text: qsTr("Conectar com Google")
                showLabel: true
                accent: dialog.accent
                onClicked: dialog.google.connectAccount()
            }

            ActionButton {
                visible: dialog.awaiting
                enabled: !dialog.google.busy
                text: qsTr("Cancelar")
                showLabel: true
                onClicked: dialog.google.cancel()
            }

            ActionButton {
                visible: dialog.connected
                enabled: !dialog.google.busy
                text: qsTr("Desconectar")
                showLabel: true
                onClicked: dialog.google.disconnectAccount()
            }

            ActionButton {
                visible: dialog.google.state === "unconfigured" || dialog.google.state === "loading"
                enabled: !dialog.google.busy
                text: qsTr("Atualizar")
                showLabel: true
                onClicked: dialog.google.refresh()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.connected && dialog.google.selection.length > 0

            ActionButton {
                text: qsTr("Voltar às playlists")
                symbol: "back"
                diameter: 30
                onClicked: dialog.google.back()
            }

            Label {
                Layout.fillWidth: true
                text: dialog.google.selection
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dialog.connected && dialog.google.entries.length === 0
                && !dialog.google.loading && dialog.google.error.length === 0
            text: dialog.google.selection.length > 0 ? qsTr("Playlist vazia") : qsTr("Nenhuma playlist do seu canal")
        }

        ListView {
            id: entries
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: dialog.connected
            clip: true
            model: dialog.google.entries

            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                id: playlistEntry
                required property var modelData
                width: entries.width - 10
                enabled: dialog.google.selection.length === 0
                contentItem: Label {
                    text: (playlistEntry.modelData.title || qsTr("Sem título"))
                        + (playlistEntry.modelData.unavailable ? qsTr(" · indisponível") : "")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: dialog.google.openPlaylist(modelData.id, modelData.title || "")
            }
        }

        Item {
            Layout.fillHeight: true
            visible: !dialog.connected
        }

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 31
            Layout.preferredHeight: 31
            running: dialog.google.loading || dialog.google.busy
            visible: running
        }

        ActionButton {
            visible: dialog.connected && (dialog.google.hasMore || dialog.google.error.length > 0)
            enabled: !dialog.google.loading
            text: dialog.google.error.length > 0 ? qsTr("Tentar novamente") : qsTr("Carregar mais")
            showLabel: true
            accent: dialog.accent
            onClicked: dialog.google.loadMore()
        }
    }

    footer: Item {
        implicitHeight: 47

        ActionButton {
            anchors.right: parent.right
            anchors.rightMargin: 18
            anchors.top: parent.top
            text: qsTr("Fechar")
            showLabel: true
            accent: dialog.accent
            onClicked: dialog.close()
        }
    }
}
