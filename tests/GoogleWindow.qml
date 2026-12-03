pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: 580
    height: 405
    visible: true
    font.family: "Noto Sans"
    required property GoogleController controller

    GoogleDialog {
        id: google
        width: 540
        height: 370
        anchors.centerIn: Overlay.overlay
        google: window.controller
        accent: "#a298ef"
    }

    Component.onCompleted: google.open()
}
