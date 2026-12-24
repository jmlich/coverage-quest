// A QML singleton declared in a qmldir and imported from a directory (Qt doc: "Singletons in QML").
import QtQuick
import "shared"

Item {
    width: Settings.scaled(50) // hit

    Component.onCompleted: {
        console.log("scaled", Settings.scaled(3), Settings.doubleScale) // hit
        Qt.quit() // hit
    }
}
