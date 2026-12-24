// Loaders with a source file (sync and asynchronous), Loader status changes, a repeating Timer and Qt.callLater.
import QtQuick

Item {
    id: root

    property int ticks: 0
    property bool asyncDone: false

    function finishWhenReady() {
        if (root.ticks >= 3 && root.asyncDone) { // hit
            Qt.quit() // hit
        }
    }

    Loader {
        source: "Panel.qml"
        onLoaded: console.log("sync", item.title) // hit
    }

    Loader {
        asynchronous: true
        source: "Panel.qml"
        onStatusChanged: console.log("status", status) // hit
        onLoaded: {
            root.asyncDone = true // hit
            root.finishWhenReady() // hit
        }
    }

    Loader {
        active: false
        source: "Lazy.qml"
        onLoaded: console.log("never loaded") // miss
    }

    Timer {
        interval: 10
        repeat: true
        running: true
        onTriggered: {
            root.ticks++ // hit
            if (root.ticks > 1000) {
                console.log("runaway timer") // miss
            }
            Qt.callLater(root.finishWhenReady) // hit
        }
    }
}
