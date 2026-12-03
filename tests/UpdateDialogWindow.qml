pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: 540
    height: 215
    visible: true
    font.family: "Noto Sans"
    required property UpdateController controller

    UpdateDialog {
        id: update
        anchors.centerIn: Overlay.overlay
        width: 495
        updater: window.controller
        accent: "#a89aef"
    }

    Component.onCompleted: update.open()
}
