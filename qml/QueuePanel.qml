pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: panel

    required property PlayerController player
    required property color accent
    width: Math.min(560, Overlay.overlay.width - 40)
    height: Math.min(540, Overlay.overlay.height - 52)
    anchors.centerIn: Overlay.overlay
    padding: 22
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: {
        player.setQueueVisible(true)
        list.currentIndex = player.currentIndex >= 0 ? player.currentIndex : (list.count > 0 ? 0 : -1)
        list.positionViewAtIndex(list.currentIndex, ListView.Contain)
        list.forceActiveFocus()
    }
    onClosed: player.setQueueVisible(false)

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
    exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 120 } }

    background: Rectangle {
        color: Theme.color("surface", "#141420")
        border.color: Theme.color("foreground", "#3affffff")
        radius: 22

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            width: 54
            height: 3
            radius: 2
            color: panel.accent
        }
    }

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            ColumnLayout {
                spacing: 1

                Text {
                    text: qsTr("Fila de reprodução")
                    color: Theme.color("foreground", "#f7f7ff")
                    font.pixelSize: 23
                    font.weight: Font.DemiBold
                }

                Text {
                    text: !panel.player.connected ? qsTr("Backend desconectado")
                        : list.count === 1 ? qsTr("1 faixa") : qsTr("%1 faixas").arg(list.count)
                    color: Theme.color("muted", "#b4bcd3")
                    font.pixelSize: 14
                }
            }

            Item { Layout.fillWidth: true }

            ActionButton {
                symbol: "close"
                text: qsTr("Fechar fila")
                onClicked: panel.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.color("foreground", "#21ffffff")
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: list
                anchors.fill: parent
                model: panel.player.queue
                clip: true
                spacing: 5
                activeFocusOnTab: true
                keyNavigationEnabled: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                function playCurrent(): void {
                    const entry = panel.player.queue[currentIndex]
                    if (entry)
                        panel.player.playQueue(entry.entryId, entry.instance)
                }
                Keys.onReturnPressed: playCurrent()
                Keys.onEnterPressed: playCurrent()
                Keys.onDeletePressed: {
                    const entry = panel.player.queue[currentIndex]
                    if (entry)
                        panel.player.removeQueue(entry.entryId, entry.instance)
                }

                delegate: TrackRow {
                    id: trackRow

                    required property var modelData
                    required property int index
                    width: list.width - (list.contentHeight > list.height ? 10 : 0)
                    entry: modelData
                    accent: panel.accent
                    currentTrack: index === panel.player.currentIndex
                    pastTrack: index < panel.player.currentIndex
                    highlighted: list.activeFocus && list.currentIndex === index
                    available: panel.player.connected && !panel.player.busy
                    showActions: true
                    actionLabel: qsTr("Opções da faixa")
                    onClicked: {
                        list.currentIndex = index
                        panel.player.playQueue(entry.entryId, entry.instance)
                    }
                    onSecondaryAction: rowMenu.popup()

                    Menu {
                        id: rowMenu

                        MenuItem {
                            text: qsTr("Mover para cima")
                            enabled: trackRow.index > 0
                            onTriggered: panel.player.moveQueue(trackRow.index, trackRow.index - 1,
                                                                trackRow.entry.entryId, trackRow.entry.instance)
                        }
                        MenuItem {
                            text: qsTr("Mover para baixo")
                            enabled: trackRow.index < list.count - 1
                            onTriggered: panel.player.moveQueue(trackRow.index, trackRow.index + 1,
                                                                trackRow.entry.entryId, trackRow.entry.instance)
                        }
                        MenuItem {
                            text: qsTr("Remover da fila")
                            onTriggered: panel.player.removeQueue(trackRow.entry.entryId, trackRow.entry.instance)
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - 20
                visible: list.count === 0
                text: qsTr("Nenhuma faixa na fila")
                font.pixelSize: 15
                color: Theme.color("muted", "#b4bcd3")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
            }
        }

        ActionButton {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Limpar fila")
            showLabel: true
            enabled: panel.player.connected && !panel.player.busy && list.count > 0
            onClicked: panel.player.clearQueue()
        }
    }
}
