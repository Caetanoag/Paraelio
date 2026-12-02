pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    required property PreferencesController preferences
    required property Appearance appearance
    width: 520
    height: 510
    visible: true

    PreferencesDialog {
        id: dialog
        objectName: "preferencesDialog"
        anchors.centerIn: Overlay.overlay
        width: 488
        preferences: window.preferences
        appearance: window.appearance
        accent: "#879dda"
    }

    Component.onCompleted: dialog.open()
}
