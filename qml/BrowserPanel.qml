pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: panel

    required property PlayerController player
    required property color accent
    readonly property bool home: player.section === "home"
    readonly property bool searching: player.section === "search"
    readonly property bool library: player.section === "library"
    readonly property bool hasCollection: !!player.collection.kind
    readonly property bool playlistLibrary: library && player.category === "playlists" && !hasCollection
    readonly property bool playlistOpen: player.collection.kind === "playlist"
    signal addTrackToPlaylist(string videoId, string title)

    function focusSearch(): void {
        if (searchEntry.visible)
            searchEntry.forceActiveFocus()
    }

    function openItem(item: var): void {
        if (!player.connected || (playlistLibrary && player.playlists.working))
            return
        if (item.videoId && !player.busy)
            player.playTrack(item.videoId)
        else if (item.browseId)
            player.openCollection(item.kind, item.browseId)
    }

    function kindLabel(kind: string): string {
        if (kind === "album")
            return qsTr("Álbum")
        if (kind === "artist")
            return qsTr("Artista")
        if (kind === "playlist")
            return qsTr("Playlist")
        return ""
    }

    function clearSelection(): void { results.positionViewAtBeginning() }

    radius: 22
    color: Theme.color("surface", "#ed141420")
    border.color: Theme.color("foreground", "#29ffffff")

    Rectangle {
        anchors.top: parent.top
        anchors.topMargin: 10
        anchors.horizontalCenter: parent.horizontalCenter
        width: 54
        height: 3
        radius: 2
        color: panel.accent
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: panel.width < 580 ? 17 : 24
        spacing: 11

        RowLayout {
            Layout.fillWidth: true
            spacing: 9

            ActionButton {
                visible: panel.hasCollection
                symbol: "back"
                text: qsTr("Voltar aos resultados")
                onClicked: {
                    panel.player.closeCollection()
                    panel.clearSelection()
                }
            }

            Text {
                Layout.fillWidth: true
                text: panel.hasCollection
                    ? (panel.player.collection.title || panel.kindLabel(panel.player.collection.kind))
                    : panel.home ? qsTr("Início") : panel.searching ? qsTr("Buscar")
                    : panel.library ? qsTr("Sua biblioteca") : qsTr("Histórico")
                color: Theme.color("foreground", "#f7f7ff")
                font.pixelSize: 24
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }

            ActionButton {
                visible: panel.playlistLibrary
                enabled: panel.player.playlists.canEdit
                symbol: "add"
                showLabel: panel.width >= 500
                text: qsTr("Criar playlist")
                onClicked: playlistDialog.openCreate()
            }

            ActionButton {
                symbol: "refresh"
                text: panel.playlistLibrary && panel.player.playlists.needsRefresh
                    ? qsTr("Atualizar playlists") : qsTr("Atualizar")
                showLabel: panel.playlistLibrary && panel.player.playlists.needsRefresh
                visible: !panel.searching || panel.hasCollection || panel.player.query.length > 0
                enabled: panel.player.connected && !panel.player.loading
                    && (!(panel.playlistLibrary || panel.playlistOpen) || !panel.player.playlists.working)
                onClicked: {
                    if (panel.playlistLibrary && panel.player.playlists.needsRefresh)
                        panel.player.playlists.refresh()
                    else
                        panel.player.refreshBrowser()
                }
            }
        }

        RowLayout {
            visible: panel.searching && !panel.hasCollection
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: searchEntry
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                font.pixelSize: 16
                leftPadding: 14
                rightPadding: 14
                selectByMouse: true
                color: Theme.color("foreground", "#f4f4fd")
                placeholderTextColor: "#a6aec6"
                placeholderText: qsTr("Música, artista, álbum ou playlist")
                Accessible.name: qsTr("Termo de busca")

                background: Rectangle {
                    radius: 12
                    color: Theme.color("input", "#0e0e18")
                    border.color: searchEntry.activeFocus ? panel.accent : Theme.color("foreground", "#32ffffff")
                }

                function submit(): void {
                    panel.player.search(text)
                    panel.clearSelection()
                }

                onAccepted: submit()
            }

            ActionButton {
                text: qsTr("Buscar")
                symbol: "search"
                showLabel: true
                diameter: 40
                accent: panel.accent
                emphasized: true
                enabled: panel.player.connected && searchEntry.text.trim().length > 0
                onClicked: searchEntry.submit()
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.preferredHeight: 33
            visible: (panel.searching || panel.library) && !panel.hasCollection
            contentWidth: filters.implicitWidth
            contentHeight: height
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: filters
                spacing: 6

                Repeater {
                    model: [
                        {key: "", label: qsTr("Tudo"), searchOnly: true},
                        {key: "songs", label: qsTr("Músicas"), searchOnly: false},
                        {key: "videos", label: qsTr("Vídeos"), searchOnly: true},
                        {key: "albums", label: qsTr("Álbuns"), searchOnly: false},
                        {key: "artists", label: qsTr("Artistas"), searchOnly: false},
                        {key: "playlists", label: qsTr("Playlists"), searchOnly: false}
                    ]

                    ActionButton {
                        required property var modelData
                        visible: panel.searching || !modelData.searchOnly
                        diameter: 32
                        text: modelData.label
                        showLabel: true
                        selected: panel.player.category === modelData.key
                        accent: panel.accent
                        onClicked: {
                            panel.player.setCategory(modelData.key)
                            panel.clearSelection()
                        }
                    }
                }
            }
        }

        RowLayout {
            visible: panel.hasCollection
            Layout.fillWidth: true
            spacing: 7

            Text {
                Layout.fillWidth: true
                text: [panel.kindLabel(panel.player.collection.kind || ""), panel.player.collection.subtitle]
                    .filter(Boolean).join(" · ")
                color: Theme.color("muted", "#b5bdd3")
                font.pixelSize: 14
                elide: Text.ElideRight
                textFormat: Text.PlainText
            }

            ActionButton {
                visible: panel.player.collectionPlayable
                enabled: panel.player.connected && !panel.player.busy
                symbol: "play"
                text: qsTr("Reproduzir")
                showLabel: true
                accent: panel.accent
                emphasized: true
                onClicked: panel.player.enqueueCollection(true)
            }

            ActionButton {
                visible: panel.player.collectionPlayable
                enabled: panel.player.connected && !panel.player.busy
                symbol: "add"
                text: qsTr("Adicionar à fila")
                showLabel: panel.width >= 580
                onClicked: panel.player.enqueueCollection(false)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.color("foreground", "#21ffffff")
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: !panel.player.connected ? qsTr("Aguardando conexão com o backend.")
                : panel.player.accountMissing && !panel.hasCollection
                       && (panel.home || panel.library || panel.searching)
                       ? qsTr("Entre no YouTube Music pelo botão Entrar.")
                : panel.player.browserError ? panel.player.browserError
                : ""
            color: panel.player.browserError ? Theme.color("danger", "#ffc0c7") : Theme.color("muted", "#bfc8dc")
            font.pixelSize: 14
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
        }

        Text {
            Layout.fillWidth: true
            visible: panel.playlistLibrary && text.length > 0
            text: panel.player.playlists.message
            color: Theme.color("muted", "#bfc8dc")
            font.pixelSize: 14
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: results
                anchors.fill: parent
                clip: true
                spacing: 5
                model: panel.player.items
                section.property: panel.home && !panel.hasCollection ? "homeSection" : ""
                section.delegate: Text {
                    required property string section
                    width: results.width
                    topPadding: 9
                    bottomPadding: 5
                    text: section
                    color: Theme.color("foreground", "#dce2f2")
                    font.pixelSize: 16
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                }
                activeFocusOnTab: count > 0
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                ScrollBar.vertical: ScrollBar {}

                function openCurrent(): void {
                    const entry = panel.player.items[currentIndex]
                    if (entry)
                        panel.openItem(entry)
                }
                Keys.onReturnPressed: openCurrent()
                Keys.onEnterPressed: openCurrent()

                delegate: TrackRow {
                    id: row
                    required property var modelData
                    required property int index
                    width: results.width - (results.contentHeight > results.height ? 10 : 0)
                    entry: modelData
                    accent: panel.accent
                    available: panel.player.connected && (showActions
                        ? panel.player.playlists.canEdit : !panel.player.busy)
                    canQueue: !!entry.videoId && !entry.offline
                    canStartRadio: !!entry.videoId && !entry.offline
                    showActions: panel.playlistLibrary && entry.kind === "playlist" && !!entry.browseId
                    showPlaylistActions: !!entry.videoId && !entry.offline
                    playlistActionsEnabled: panel.player.playlists.canEdit && !panel.player.loading
                    highlighted: results.activeFocus && results.currentIndex === index
                    actionLabel: showActions ? qsTr("Gerenciar playlist") : qsTr("Adicionar à fila")
                    detail: [entry.subtitle, panel.kindLabel(entry.kind),
                             showActions && !entry.owned ? qsTr("Somente leitura") : ""]
                        .filter(Boolean).join(" · ")
                    onClicked: {
                        results.currentIndex = index
                        panel.openItem(entry)
                    }
                    onSecondaryAction: {
                        if (row.showActions)
                            playlistDialog.openPlaylist(row.entry)
                        else
                            panel.player.addTrack(row.entry.videoId)
                    }
                    onRadioRequested: panel.player.startRadio(entry.videoId)
                    onPlaylistActionsRequested: {
                        playlistActions.track = row.entry
                        playlistActions.playlistId = panel.player.collection.browseId || ""
                        playlistActions.canRemove = panel.playlistOpen && panel.player.collection.owned
                            && !!row.entry.setVideoId
                        playlistActions.popup()
                    }
                }
            }

            BusyIndicator {
                anchors.centerIn: parent
                visible: running
                running: panel.player.loading && results.count === 0
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - 30
                visible: results.count === 0 && panel.player.connected && !panel.player.loading
                    && panel.player.browserError.length === 0
                text: panel.hasCollection ? qsTr("Nenhuma faixa disponível.")
                    : panel.home ? qsTr("Nenhuma recomendação disponível.")
                    : panel.searching && panel.player.query.length === 0 ? qsTr("O que você quer ouvir?")
                    : panel.player.section === "history" ? qsTr("Nenhuma reprodução registrada.")
                    : qsTr("Nenhum resultado.")
                color: Theme.color("muted", "#aeb7cd")
                font.pixelSize: 15
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
            }
        }

        ActionButton {
            Layout.alignment: Qt.AlignHCenter
            visible: panel.player.hasMore || (panel.player.loading && panel.player.items.length > 0)
            enabled: panel.player.connected && !panel.player.loading
                && (!panel.playlistLibrary || !panel.player.playlists.working)
            showLabel: true
            text: panel.player.loading ? qsTr("Carregando…") : qsTr("Carregar mais")
            onClicked: panel.player.loadMore()
        }
    }

    Menu {
        id: playlistActions
        property var track: ({})
        property string playlistId: ""
        property bool canRemove: false

        MenuItem {
            text: qsTr("Adicionar à playlist…")
            enabled: panel.player.playlists.canEdit
            onTriggered: panel.addTrackToPlaylist(playlistActions.track.videoId, playlistActions.track.title)
        }

        MenuItem {
            text: qsTr("Remover desta playlist")
            visible: playlistActions.canRemove
            height: visible ? implicitHeight : 0
            enabled: panel.player.playlists.canEdit && !panel.player.loading
            onTriggered: panel.player.removePlaylistTrack(playlistActions.playlistId, playlistActions.track)
        }
    }

    PlaylistDialog {
        id: playlistDialog
        anchors.centerIn: Overlay.overlay
        width: Math.min(510, panel.width - 30)
        playlists: panel.player.playlists
        accent: panel.accent
    }

    Connections {
        target: panel.player.account
        function onSessionChanged(): void {
            playlistDialog.close()
            playlistActions.close()
        }
    }
}
