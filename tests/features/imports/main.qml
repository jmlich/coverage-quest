import QtQuick
import "stateful.js" as Stateful
import "shared.js" as Shared
import "module.mjs" as Module

QtObject {
    Component.onCompleted: {
        Stateful.add(1, 2) // hit
        Shared.remember("a", 1) // hit
        Shared.remember("a", 2) // hit
        Module.square(4) // hit
        Qt.quit() // hit
    }
}
