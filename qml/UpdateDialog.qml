pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog
    required property UpdateController updater
    required property color accent
    readonly property string state: updater.state
    readonly property bool preparing: state === "preparing" || state === "cancelling"

    title: qsTr("Atualização do Paraelio Music")
    modal: true
    focus: true
    padding: 18
    closePolicy: state === "installing" ? Popup.NoAutoClose : Popup.CloseOnEscape

    palette {
        window: Theme.color("surface", "#151622")
        windowText: Theme.color("foreground", "#f3f5fc")
        text: Theme.color("foreground", "#f3f5fc")
        buttonText: Theme.color("foreground", "#f3f5fc")
    }

    background: Rectangle {
        radius: 18
        color: Theme.color("surface", "#151622")
        border.color: Theme.color("border", "#3a435a")
    }

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: dialog.updater.candidate
                ? qsTr("Versão instalada: %1 · No GitHub: %2").arg(dialog.updater.current).arg(dialog.updater.candidate)
                : qsTr("Versão instalada: %1").arg(dialog.updater.current)
            color: Theme.color("foreground", "#f3f5fc")
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            textFormat: Text.PlainText
            color: Theme.color("foreground", "#f3f5fc")
            wrapMode: Text.Wrap
            text: {
                switch (dialog.state) {
                case "checking": return qsTr("Consultando o GitHub…")
                case "current": return qsTr("O Paraelio Music está atualizado.")
                case "available": return qsTr("Uma nova versão está disponível.")
                case "incompatible": return dialog.updater.message.length > 0
                    ? dialog.updater.message
                    : qsTr("Consulte o release no GitHub para atualizar esta instalação.")
                case "downloading": return qsTr("Baixando o pacote…")
                case "preparing": return qsTr("Verificando o pacote e testando a inicialização…")
                case "cancelling": return qsTr("Cancelando…")
                case "ready": return qsTr("Pacote verificado. Instalar e reiniciar o Paraelio Music agora?")
                case "installing": return qsTr("Fechando o Paraelio Music para instalar a atualização…")
                default: return dialog.updater.message
                }
            }
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: dialog.state === "downloading" || dialog.preparing
            value: dialog.updater.progress
            indeterminate: dialog.preparing
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 7

            ActionButton {
                visible: dialog.updater.releaseUrl.toString().length > 0 && dialog.state !== "installing"
                text: qsTr("Notas do release")
                showLabel: true
                onClicked: Qt.openUrlExternally(dialog.updater.releaseUrl)
            }

            Item { Layout.fillWidth: true }

            ActionButton {
                visible: dialog.state === "error" || dialog.state === "rate-limited"
                text: qsTr("Consultar novamente")
                showLabel: true
                onClicked: dialog.updater.check()
            }

            ActionButton {
                visible: dialog.state === "available"
                text: qsTr("Baixar")
                showLabel: true
                accent: dialog.accent
                onClicked: dialog.updater.download()
            }

            ActionButton {
                visible: dialog.state === "ready"
                text: qsTr("Instalar e reiniciar")
                showLabel: true
                accent: dialog.accent
                onClicked: dialog.updater.install()
            }

            ActionButton {
                visible: dialog.state === "downloading" || dialog.state === "preparing"
                    || dialog.state === "ready"
                text: qsTr("Cancelar")
                showLabel: true
                onClicked: dialog.updater.cancel()
            }

            ActionButton {
                visible: dialog.state !== "installing"
                text: qsTr("Fechar")
                showLabel: true
                onClicked: dialog.close()
            }
        }
    }
}
