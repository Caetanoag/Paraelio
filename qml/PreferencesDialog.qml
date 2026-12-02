pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    required property PreferencesController preferences
    required property color accent
    readonly property bool editable: preferences.connected && preferences.loaded
        && !preferences.busy
    readonly property bool dirty: autoplay.checked !== preferences.autoplay
        || syncHistory.checked !== preferences.syncHistory || mpris.checked !== preferences.mpris
        || cacheEnabled.checked !== preferences.cacheEnabled

    title: qsTr("Preferências")
    modal: true
    focus: true
    padding: 21
    closePolicy: Popup.CloseOnEscape

    palette {
        window: "#151622"
        windowText: "#f3f5fc"
        base: "#202232"
        text: "#f3f5fc"
        button: "#252739"
        buttonText: "#f3f5fc"
    }

    background: Rectangle {
        radius: 18
        color: "#151622"
        border.color: "#3a435a"
    }

    function readValues(): void {
        autoplay.checked = preferences.autoplay
        syncHistory.checked = preferences.syncHistory
        mpris.checked = preferences.mpris
        cacheEnabled.checked = preferences.cacheEnabled
    }

    onOpened: {
        readValues()
        preferences.load()
    }

    Connections {
        target: dialog.preferences
        function onValuesChanged(): void { dialog.readValues() }
    }

    contentItem: ColumnLayout {
        spacing: 8

        ColumnLayout {
            Layout.fillWidth: true
            enabled: dialog.editable
            spacing: 2

            CheckBox {
                id: autoplay
                Layout.fillWidth: true
                text: qsTr("Recomendações ao fim da fila")
            }
            CheckBox {
                id: syncHistory
                Layout.fillWidth: true
                text: qsTr("Sincronizar o histórico com o YouTube Music")
            }
            CheckBox {
                id: mpris
                Layout.fillWidth: true
                text: qsTr("Controles de mídia do sistema (MPRIS)")
            }
            CheckBox {
                id: cacheEnabled
                Layout.fillWidth: true
                text: qsTr("Usar cache de áudio")
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            visible: text.length > 0
            text: dialog.preferences.message || (dialog.preferences.connected ? ""
                : qsTr("Aguardando conexão com o backend."))
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 5

            ActionButton {
                text: qsTr("Fechar")
                showLabel: true
                onClicked: dialog.close()
            }
            Item { Layout.fillWidth: true }
            ActionButton {
                text: qsTr("Carregar novamente")
                showLabel: true
                visible: dialog.preferences.connected && !dialog.preferences.loaded && !dialog.preferences.busy
                onClicked: dialog.preferences.load()
            }
            ActionButton {
                text: qsTr("Salvar")
                showLabel: true
                visible: dialog.preferences.loaded
                emphasized: enabled
                accent: dialog.accent
                enabled: dialog.editable && dialog.dirty
                onClicked: dialog.preferences.save(autoplay.checked, syncHistory.checked, mpris.checked,
                                                   cacheEnabled.checked)
            }
            ActionButton {
                text: qsTr("Reiniciar e aplicar")
                showLabel: true
                accent: dialog.accent
                emphasized: enabled
                visible: dialog.preferences.managed && dialog.preferences.restartRequired
                enabled: dialog.editable && !dialog.dirty
                onClicked: dialog.preferences.restartBackend()
            }
        }
    }
}
