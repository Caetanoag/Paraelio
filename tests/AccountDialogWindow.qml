pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    required property AccountController account
    width: 560
    height: 510
    visible: true

    AccountDialog {
        id: dialog
        objectName: "accountDialog"
        width: 500
        account: window.account
        accent: "#879dda"
    }

    Component.onCompleted: dialog.open()
}
