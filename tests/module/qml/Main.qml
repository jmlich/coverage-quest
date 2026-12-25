import QtQuick
import QtQml.WorkerScript

// Typed functions and bindings: qmlcachegen compiles them to C++ in a QML module.
Item {
    id: root

    property int base: 3
    property int doubled: base * 2 // hit

    function add(a: int, b: int): int {
        let sum = a + b // hit
        if (sum > 100) {
            return 100 // miss
        }
        return sum // hit
    }

    function untyped(a) {
        return a + 1 // hit
    }

    function neverCalled(a: int): int {
        return a * 3 // miss
    }

    // qmlcachegen compiles the worker JS too.
    WorkerScript {
        source: "worker.js"
        onReadyChanged: sendMessage(2) // hit
        onMessage: Qt.quit() // hit
    }

    Component.onCompleted: {
        base = add(1, 2) // hit
        untyped(1) // hit
    }
}
