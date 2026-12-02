pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    required property PlaylistController playlists
    width: 560
    height: 420
    visible: true

    PlaylistDialog {
        id: dialog
        objectName: "playlistDialog"
        width: 480
        playlists: window.playlists
        accent: "#879dda"
    }

    function managePlaylist(): void {
        dialog.openPlaylist({title: "Test playlist", browseId: "PLtest", owned: true})
    }

    Component.onCompleted: managePlaylist()
}
