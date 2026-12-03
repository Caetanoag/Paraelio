import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 520
    height: 310
    visible: true
    required property LyricsController controller

    LyricsPanel {
        anchors.fill: parent
        lyrics: controller
        accent: "#bc98fb"
    }
}
