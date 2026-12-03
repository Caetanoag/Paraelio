pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: 670
    height: 455
    visible: true
    font.family: "Noto Sans"
    required property DownloadsController controller

    DownloadsDialog {
        id: downloads
        width: 630
        height: 415
        anchors.centerIn: Overlay.overlay
        downloads: window.controller
        accent: "#a298ef"
    }

    Component.onCompleted: downloads.open()
}
