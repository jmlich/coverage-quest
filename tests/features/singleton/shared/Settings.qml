// A QML singleton: one instance shared by every file that imports this directory.
pragma Singleton
import QtQml

QtObject {
    property int scale: 2
    property int doubleScale: scale * 2 // hit

    function scaled(value) {
        return value * scale // hit
    }

    function reset() {
        scale = 1 // miss
    }
}
