import QtQuick
import "platform"

// The app loads qrc:/qrcalias/platform/Button.qml, which qrcalias.qrc maps to platform.kirigami/Button.qml, as the
// platform components of harbour-amazfish do. The report must find the file through the .qrc, not by its name.
Item {
    Button {
        id: button
    }

    Component.onCompleted: {
        button.press() // hit
        Qt.quit() // hit
    }
}
